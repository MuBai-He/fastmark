use std::ffi::c_int;

unsafe extern "C" {
    fn leaf_kde_test(software: bool) -> c_int;
}

#[test]
#[ignore = "requires a graphical display and a working Qt WebEngine sandbox"]
fn edit_scroll_and_preview() {
    let software = std::env::var_os("LEAFMARK_TEST_SOFTWARE").is_some();
    assert_eq!(unsafe { leaf_kde_test(software) }, 0);
}
