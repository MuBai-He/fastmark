use pulldown_cmark::{Event, Options, Parser, html};

const BOUNDARY: &str = "<!--fastmark:block-->";

#[derive(Default)]
pub struct Rendered {
    pub blocks: Vec<String>,
    pub lines: Vec<std::ops::Range<usize>>,
    pub line_count: usize,
}
pub fn render(source: &str) -> Rendered {
    let options = Options::ENABLE_TABLES
        | Options::ENABLE_TASKLISTS
        | Options::ENABLE_STRIKETHROUGH
        | Options::ENABLE_FOOTNOTES
        | Options::ENABLE_MATH
        | Options::ENABLE_GFM;
    let mut depth = 0usize;
    // One HTML writer for the document keeps footnote numbering consistent across blocks.
    let line_breaks: Vec<_> = source.match_indices('\n').map(|(i, _)| i).collect();
    let mut ranges = Vec::new();
    let mut start = 0;
    let events = Parser::new_ext(source, options)
        .into_offset_iter()
        .flat_map(|(event, range)| {
            if depth == 0 {
                start = line_breaks.partition_point(|offset| *offset < range.start);
            }
            match &event {
                Event::Start(_) => depth += 1,
                Event::End(_) => depth -= 1,
                _ => {}
            }
            let safe = match event {
                Event::Html(text) | Event::InlineHtml(text) => Event::Text(text),
                other => other,
            };
            let boundary = (depth == 0).then(|| {
                let end = source[..range.end].trim_end_matches(['\n', '\r']).len();
                let last = line_breaks.partition_point(|offset| *offset < end);
                ranges.push(start..last + 1);
                Event::Html(BOUNDARY.into())
            });
            [Some(safe), boundary].into_iter().flatten()
        });
    let mut rendered = String::with_capacity(source.len());
    html::push_html(&mut rendered, events);
    let (lines, blocks) = ranges
        .into_iter()
        .zip(rendered.split(BOUNDARY))
        .filter(|(_, s)| !s.trim().is_empty())
        .map(|(line, s)| (line, s.to_owned()))
        .unzip();
    Rendered {
        blocks,
        lines,
        line_count: line_breaks.len() + 1,
    }
}

pub fn changed_range(old: &[String], new: &[String]) -> (usize, usize, usize) {
    let prefix = old.iter().zip(new).take_while(|(a, b)| a == b).count();
    let suffix = old[prefix..]
        .iter()
        .rev()
        .zip(new[prefix..].iter().rev())
        .take_while(|(a, b)| a == b)
        .count();
    (prefix, old.len() - prefix - suffix, new.len() - suffix)
}

#[cfg(test)]
mod tests {
    use super::*;
    fn blocks(text: &str) -> Vec<String> {
        render(text).blocks
    }
    #[test]
    fn source_lines_follow_top_level_blocks() {
        assert_eq!(
            render("# 中文\n\n- one\n- two\n\nend").lines,
            [0..1, 2..4, 5..6]
        );
    }
    #[test]
    fn markdown_and_math_contexts() {
        let doc = blocks("# 例子\n\n- [x] 好\n\n|a|b|\n|-|-|\n|1|2|\n\n~~old~~ $x^2$\n\n$$\nx+y\n$$\n\n`$code$`\n\n```rs\n$x$\n```\n\n<script>alert(1)</script>").join("");
        for marker in [
            "<h1>",
            "checkbox",
            "<table>",
            "<del>",
            "math-inline",
            "math-display",
            "<code>$code$</code>",
            "&lt;script&gt;",
        ] {
            assert!(doc.contains(marker), "{marker}: {doc}");
        }
        assert_eq!(doc.matches("class=\"math ").count(), 2);
    }
    #[test]
    fn diff_handles_insert_remove_and_no_change() {
        let old = blocks("one\n\ntwo\n\nthree");
        for text in [
            "one\n\nchanged\n\nthree",
            "intro\n\none\n\ntwo\n\nthree",
            "one",
            "",
            "one\n\ntwo\n\nthree",
        ] {
            let new = blocks(text);
            let (start, removed, end) = changed_range(&old, &new);
            let mut rebuilt = old.clone();
            rebuilt.splice(start..start + removed, new[start..end].iter().cloned());
            assert_eq!(rebuilt, new);
        }
    }
}
