use std::ffi::c_int;

unsafe extern "C" {
    fn fastmark_kde_test(software: bool, long_example: *const std::ffi::c_char) -> c_int;
}

#[test]
#[ignore = "requires a graphical display and a working Qt WebEngine sandbox"]
fn edit_scroll_and_preview() {
    let software = std::env::var_os("FASTMARK_TEST_SOFTWARE").is_some();
    let example = std::ffi::CString::new(concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/examples/长文综合测试.md"
    ))
    .unwrap();
    assert_eq!(unsafe { fastmark_kde_test(software, example.as_ptr()) }, 0);
}
