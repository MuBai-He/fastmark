use std::{env, fs, path::Path, path::PathBuf, process::Command};

fn assets(dir: &Path, entries: &mut Vec<PathBuf>) {
    for entry in fs::read_dir(dir).unwrap() {
        let path = entry.unwrap().path();
        if path.is_dir() {
            assets(&path, entries);
        } else {
            entries.push(path);
        }
    }
}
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
    let root = PathBuf::from(env::var_os("CARGO_MANIFEST_DIR").unwrap()).join("assets");
    let mut entries = Vec::new();
    assets(&root, &mut entries);
    entries.sort();
    let mut xml = String::from("<RCC><qresource prefix='/fastmark'>");
    for file in entries {
        let name = file.strip_prefix(&root).unwrap().to_str().unwrap();
        let path = file
            .to_str()
            .unwrap()
            .replace('&', "&amp;")
            .replace('<', "&lt;");
        xml.push_str(&format!("<file alias='{name}'>{path}</file>"));
    }
    xml.push_str("</qresource></RCC>");
    let qrc = out.join("assets.qrc");
    fs::write(&qrc, xml).unwrap();
    run(Command::new("cmake")
        .arg("-S")
        .arg("native")
        .arg("-B")
        .arg(&out)
        .arg(format!("-DFASTMARK_QRC={}", qrc.display()))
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
