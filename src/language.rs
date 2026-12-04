use std::io::{Error, ErrorKind};

unsafe extern "C" {
    fn fastmark_uses_chinese() -> bool;
}

pub fn message(english: &'static str, chinese: &'static str) -> &'static str {
    if unsafe { fastmark_uses_chinese() } {
        chinese
    } else {
        english
    }
}

pub fn file_error(error: Error) -> String {
    let (en, zh) = match error.kind() {
        ErrorKind::InvalidData => (
            "The file is not valid UTF-8.",
            "文件不是有效的 UTF-8 文本。",
        ),
        ErrorKind::NotFound => ("File or directory not found.", "找不到文件或目录。"),
        ErrorKind::PermissionDenied => ("Permission denied.", "权限不足。"),
        ErrorKind::IsADirectory => ("The path is a directory.", "所选路径是目录。"),
        ErrorKind::NotADirectory => (
            "A path component is not a directory.",
            "路径中的一部分不是目录。",
        ),
        ErrorKind::ReadOnlyFilesystem => ("The file system is read-only.", "文件系统为只读。"),
        ErrorKind::StorageFull => ("No space left on the device.", "设备上没有可用空间。"),
        ErrorKind::FileTooLarge => ("The file is too large.", "文件过大。"),
        _ => return error.to_string(),
    };
    let description = message(en, zh);
    match error.raw_os_error() {
        Some(code) => format!("{description} ({code})"),
        None => description.to_owned(),
    }
}
