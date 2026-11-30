use pulldown_cmark::{Alignment, Event, Options, Parser, Tag};
use std::collections::HashMap;
use std::ops::Range;

#[derive(Default)]
pub struct Rendered {
    pub blocks: Vec<Vec<u8>>,
    pub lines: Vec<Range<usize>>,
    pub line_count: usize,
    pub notes: HashMap<usize, usize>,
}

// Each top-level block is a standalone stream for native/block.cpp. Small tags
// cost one byte. String operands carry their UTF-8 byte length as unsigned LEB128.
fn string(out: &mut Vec<u8>, op: u8, value: &str) {
    out.push(op);
    let mut n = value.len();
    while n >= 128 {
        out.push(n as u8 | 128);
        n >>= 7;
    }
    out.push(n as u8);
    out.extend_from_slice(value.as_bytes());
}

pub fn render(source: &str) -> Rendered {
    let options = Options::ENABLE_TABLES
        | Options::ENABLE_TASKLISTS
        | Options::ENABLE_STRIKETHROUGH
        | Options::ENABLE_FOOTNOTES
        | Options::ENABLE_MATH
        | Options::ENABLE_GFM;
    let breaks: Vec<_> = source.match_indices('\n').map(|(i, _)| i).collect();
    let mut doc = Rendered {
        line_count: breaks.len() + 1,
        ..Default::default()
    };
    let mut depth = 0;
    let mut start = 0;
    let mut bytes = Vec::new();
    let mut notes = HashMap::new();
    for (event, range) in Parser::new_ext(source, options).into_offset_iter() {
        if depth == 0 {
            start = breaks.partition_point(|&i| i < range.start);
        }
        match event {
            Event::Start(tag) => {
                depth += 1;
                match tag {
                    Tag::Heading { level, .. } => bytes.push(b'0' + level as u8),
                    Tag::Paragraph => bytes.push(b'p'),
                    Tag::BlockQuote(_) => bytes.push(b'q'),
                    Tag::CodeBlock(_) => bytes.push(b'c'),
                    Tag::List(Some(n)) => string(&mut bytes, b'O', &n.to_string()),
                    Tag::List(None) => bytes.push(b'u'),
                    Tag::Item => bytes.push(b'i'),
                    Tag::Strong => bytes.push(b'b'),
                    Tag::Emphasis => bytes.push(b'e'),
                    Tag::Strikethrough => bytes.push(b's'),
                    Tag::Link { dest_url, .. } => string(&mut bytes, b'L', &dest_url),
                    Tag::Image { dest_url, .. } => string(&mut bytes, b'I', &dest_url),
                    Tag::Table(alignment) => {
                        let cols: String = alignment
                            .iter()
                            .map(|a| match a {
                                Alignment::Center => 'c',
                                Alignment::Right => 'r',
                                _ => 'l',
                            })
                            .collect();
                        string(&mut bytes, b'T', &cols);
                    }
                    Tag::TableHead => bytes.push(b'h'),
                    Tag::TableRow => bytes.push(b'r'),
                    Tag::TableCell => bytes.push(b'd'),
                    Tag::FootnoteDefinition(label) => {
                        let next = notes.len() + 1;
                        let id = *notes.entry(label).or_insert(next);
                        doc.notes.insert(id, doc.blocks.len());
                        string(&mut bytes, b'F', &id.to_string());
                    }
                    _ => bytes.push(b'g'),
                }
            }
            Event::End(_) => {
                depth -= 1;
                bytes.push(b'/');
            }
            Event::Text(s) | Event::Html(s) | Event::InlineHtml(s) => string(&mut bytes, b't', &s),
            Event::Code(s) => string(&mut bytes, b'k', &s),
            Event::InlineMath(s) => string(&mut bytes, b'm', &s),
            Event::DisplayMath(s) => string(&mut bytes, b'M', &s),
            Event::HardBreak => bytes.push(b'n'),
            Event::SoftBreak => bytes.push(b' '),
            Event::Rule => bytes.push(b'-'),
            Event::TaskListMarker(done) => bytes.push(if done { b'+' } else { b'_' }),
            Event::FootnoteReference(label) => {
                let next = notes.len() + 1;
                let id = notes.entry(label).or_insert(next);
                string(&mut bytes, b'f', &id.to_string());
            }
        }
        if depth == 0 {
            let end = source[..range.end].trim_end_matches(['\n', '\r']).len();
            let last = breaks.partition_point(|&i| i < end);
            doc.lines.push(start..last + 1);
            doc.blocks.push(std::mem::take(&mut bytes));
        }
    }
    doc
}

pub fn shared_edges(old: &[Vec<u8>], new: &[Vec<u8>]) -> (usize, usize) {
    let prefix = old.iter().zip(new).take_while(|(a, b)| a == b).count();
    let suffix = old[prefix..]
        .iter()
        .rev()
        .zip(new[prefix..].iter().rev())
        .take_while(|(a, b)| a == b)
        .count();
    (prefix, suffix)
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn native_blocks_keep_context_and_offsets() {
        let doc = render("# 中文\n\n- one\n- two\n\n`$x$` $y$ <b>\n\n[^x]: note");
        assert_eq!(&doc.lines[..3], &[0..1, 2..4, 5..6]);
        assert!(doc.blocks[2].windows(5).any(|x| x == b"k\x03$x$"));
        assert!(doc.blocks[2].windows(3).any(|x| x == b"m\x01y"));
        assert!(doc.blocks[2].windows(5).any(|x| x == b"t\x03<b>"));
        assert_eq!(doc.notes.get(&1), Some(&3));
    }
    #[test]
    fn reuse_insert_delete_and_unchanged() {
        let a = render("a\n\nb\n\nc").blocks;
        for (s, expected) in [
            ("a\n\nc", (1, 1)),
            ("x\n\na\n\nb\n\nc", (0, 3)),
            ("a\n\nb\n\nc", (3, 0)),
        ] {
            assert_eq!(shared_edges(&a, &render(s).blocks), expected);
        }
    }
}
