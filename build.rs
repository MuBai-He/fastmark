use std::{env, fs, path::Path, path::PathBuf, process::Command};

fn run(command: &mut Command) {
    assert!(
        command
            .status()
            .expect("CMake and a C++ compiler are required")
            .success(),
        "failed to build the KDE frontend"
    );
}
fn main() {
    for dir in ["assets", "native"] {
        println!("cargo:rerun-if-changed={dir}");
    }
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    run(Command::new("cmake")
        .arg("-S")
        .arg("native")
        .arg("-B")
        .arg(&out)
        .arg("-DCMAKE_BUILD_TYPE=Release"));
    run(Command::new("cmake")
        .arg("--build")
        .arg(&out)
        .args(["--parallel", "3"]));
    println!("cargo:rustc-link-search=native={}", out.display());
    println!("cargo:rustc-link-lib=static=fastmark_kde");
    // CMake resolves include paths, transitive targets and platform library paths.
    for path in fs::read_to_string(out.join("qt-libraries.txt"))
        .unwrap()
        .lines()
    {
        let lib = Path::new(path);
        println!(
            "cargo:rustc-link-search=native={}",
            lib.parent().unwrap().display()
        );
        let name = lib
            .file_name()
            .unwrap()
            .to_str()
            .unwrap()
            .trim_start_matches("lib")
            .split(".so")
            .next()
            .unwrap();
        println!("cargo:rustc-link-lib=dylib={name}");
    }
    println!("cargo:rustc-link-lib=dylib=stdc++");
}
