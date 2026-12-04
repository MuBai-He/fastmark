use crate::language::message;
use std::fs::{self, File, OpenOptions};
use std::io::{self, Read, Write};
use std::os::unix::fs::{MetadataExt, OpenOptionsExt};
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicU64, Ordering};

#[derive(Default)]
pub struct Document {
    path: Option<PathBuf>,
    version: Option<(u64, u64, i64, i64, u64)>,
    bom: bool,
    crlf: bool,
}

fn version(meta: &fs::Metadata) -> (u64, u64, i64, i64, u64) {
    (
        meta.dev(),
        meta.ino(),
        meta.mtime(),
        meta.mtime_nsec(),
        meta.len(),
    )
}
fn conflict() -> io::Error {
    io::Error::other(message(
        "The file has changed on disk. Use Save As to keep your changes.",
        "磁盘文件已改变。可用“另存为”保留当前修改。",
    ))
}

impl Document {
    pub fn open(path: &Path) -> io::Result<(Self, String)> {
        let path = std::path::absolute(path)?;
        let mut file = File::open(&path)?;
        let before = version(&file.metadata()?);
        let mut raw = String::new();
        file.read_to_string(&mut raw)?;
        if raw.contains('\0') {
            return Err(io::Error::other(message(
                "The file contains binary data.",
                "文件包含二进制数据",
            )));
        }
        if before != version(&file.metadata()?) {
            return Err(conflict());
        }
        let bom = raw.starts_with('\u{feff}');
        let text = raw.strip_prefix('\u{feff}').unwrap_or(&raw);
        let crlf = text
            .split_once('\n')
            .is_some_and(|(first, _)| first.ends_with('\r'));
        Ok((
            Self {
                path: Some(path),
                version: Some(before),
                bom,
                crlf,
            },
            text.replace("\r\n", "\n"),
        ))
    }
    pub fn save(&mut self, path: &Path, text: &str) -> io::Result<()> {
        static NEXT: AtomicU64 = AtomicU64::new(0);
        let path = std::path::absolute(path)?;
        let target = match fs::canonicalize(&path) {
            Ok(target) => target,
            Err(e) if e.kind() == io::ErrorKind::NotFound && !path.is_symlink() => path.clone(),
            Err(e) => return Err(e),
        };
        let dir = target
            .parent()
            .ok_or_else(|| io::Error::other(message("Invalid file name.", "无效的文件名")))?;
        let parent = File::open(dir)?;
        parent.lock()?; // Serialize concurrent Fastmark saves across the compare-and-rename.
        let check = || -> io::Result<()> {
            if self.path.as_ref() == Some(&path)
                && fs::metadata(&path).ok().map(|m| version(&m)) != self.version
            {
                return Err(conflict());
            }
            Ok(())
        };
        check()?;
        let (temp, mut file) = loop {
            let temp = dir.join(format!(
                ".fastmark-{}-{}",
                std::process::id(),
                NEXT.fetch_add(1, Ordering::Relaxed)
            ));
            match OpenOptions::new()
                .write(true)
                .create_new(true)
                .mode(0o600)
                .open(&temp)
            {
                Ok(f) => break (temp, f),
                Err(e) if e.kind() == io::ErrorKind::AlreadyExists => continue,
                Err(e) => return Err(e),
            }
        };
        let result: io::Result<_> = (|| {
            if self.bom {
                file.write_all(b"\xef\xbb\xbf")?;
            }
            if self.crlf {
                file.write_all(text.replace('\n', "\r\n").as_bytes())?;
            } else {
                file.write_all(text.as_bytes())?;
            }
            if let Ok(meta) = fs::metadata(&target) {
                file.set_permissions(meta.permissions())?;
            }
            file.sync_all()?;
            let saved = version(&file.metadata()?);
            check()?;
            fs::rename(&temp, &target)?;
            Ok(saved)
        })();
        if result.is_err() {
            let _ = fs::remove_file(&temp);
        }
        self.version = Some(result?);
        self.path = Some(path);
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn roundtrip_and_conflict() {
        let path = std::env::temp_dir().join(format!("fastmark-file-test-{}", std::process::id()));
        fs::write(&path, b"\xef\xbb\xbfone\r\ntwo").unwrap();
        let (mut doc, text) = Document::open(&path).unwrap();
        assert_eq!(text, "one\ntwo");
        doc.save(&path, "three\nfour").unwrap();
        assert_eq!(fs::read(&path).unwrap(), b"\xef\xbb\xbfthree\r\nfour");
        fs::write(&path, "external").unwrap();
        assert!(doc.save(&path, "changed").is_err());
        assert_eq!(fs::read_to_string(&path).unwrap(), "external");
        fs::remove_file(path).unwrap();
    }
}
