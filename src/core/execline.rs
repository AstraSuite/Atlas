//! Command lines with field codes (`%f`, `%F`, `%d`, ...) for `/bin/sh`: menu actions, Open With
//! and the custom transfer command.

use super::desktop::shell_quote;

/// Which quotes, `$( )` and backticks are open in a shell's text, read one character at a time.
#[derive(Default)]
struct OpenQuotes {
    open: Vec<char>, // the innermost last
    previous: char,
    escaped: bool,
}

impl OpenQuotes {
    fn read(&mut self, c: char) {
        let was_escaped = std::mem::take(&mut self.escaped);
        if !was_escaped {
            let last = self.open.last().copied();
            if c == '\\' && last != Some('\'') {
                self.escaped = true;
            } else if last.is_some_and(|q| c == if q == '(' { ')' } else { q }) {
                self.open.pop();
            } else if match last {
                Some('\'') => false,
                Some('"') => c == '`' || (c == '(' && self.previous == '$'),
                _ => matches!(c, '"' | '\'' | '(' | '`'),
            } {
                self.open.push(c);
            }
        }
        self.previous = if was_escaped { '\0' } else { c };
    }

    /// The quote the next character stands in.
    fn quote(&self) -> Option<char> {
        self.open.last().copied().filter(|c| matches!(c, '"' | '\''))
    }

    /// In a quoted part of the line itself, not of a `$( )` in it.
    fn in_text(&self) -> bool {
        self.open.len() == 1 && self.quote().is_some()
    }
}

/// Whether the quoted part that `quotes` has just entered reads like a command (`"convert %f x"`)
/// rather than like one word (`"%f"`): another shell may be given it.
fn reads_like_command(quotes: &OpenQuotes, rest: &[char]) -> bool {
    let mut ahead = OpenQuotes { open: quotes.open.clone(), ..Default::default() };
    for &c in rest {
        if ahead.in_text() && " \t\n;&|<>()`".contains(c) {
            return true;
        }
        ahead.read(c);
        if ahead.open.is_empty() {
            break;
        }
    }
    false
}

/// `value` as one word for a shell, as it is when it needs no quotes.
fn shell_word(value: &str) -> String {
    let plain = |c: char| c.is_alphanumeric() || "_@%+=:,./-".contains(c);
    if !value.is_empty() && value.chars().all(plain) { value.to_string() } else { shell_quote(value) }
}

/// The arguments for `/bin/sh` that run `line` with its codes filled in.
///
/// A path never becomes part of the command's text. It is an argument of the shell, and the code
/// becomes a reference to it, `"${1}"`. Putting quoted paths into the text one code after another
/// lets a name out of its quotes: in `%F;command;.png` the `%F` is replaced as well, with quotes
/// that end the ones around it. Quotes the line itself has around a code (`"%f"`) do the same.
///
/// A line can start another shell with the code in its text, `sh -c "convert %f out.png"`. The
/// path is in single quotes there, for that shell. Quotes of the line's own around the code in
/// such a text (`sh -c "convert '%f' out.png"`) undo that; such a line should read
/// `$ATLAS_SELECTED_PATHS` instead.
///
/// A code without values disappears, and one that isn't in `codes` stays as it is.
pub fn shell_arguments(line: &str, codes: &[(char, Vec<String>)]) -> Vec<String> {
    let line: Vec<char> = line.chars().collect();
    let mut command = String::new();
    let mut values: Vec<String> = Vec::new();
    let mut quotes = OpenQuotes::default();
    let mut nested = false;
    let mut i = 0;
    while i < line.len() {
        let c = line[i];
        let code = if c == '%' && !quotes.escaped { line.get(i + 1) } else { None };
        if let Some((_, found)) = codes.iter().find(|(name, _)| Some(name) == code) {
            i += 2;
            if found.is_empty() {
                continue;
            }
            let first = values.len();
            if nested && quotes.in_text() {
                values.push(found.iter().map(|v| shell_word(v)).collect::<Vec<_>>().join(" "));
            } else {
                values.extend(found.iter().cloned());
            }
            let references: Vec<String> = (first..values.len()).map(|n| format!("\"${{{}}}\"", n + 1)).collect();
            // Close the quotes around the code, and open them again after it.
            let quote = quotes.quote().map(String::from).unwrap_or_default();
            command += &format!("{quote}{}{quote}", references.join(" "));
            continue;
        }
        let was_in_text = quotes.in_text();
        quotes.read(c);
        command.push(c);
        i += 1;
        if !was_in_text && quotes.in_text() {
            nested = reads_like_command(&quotes, &line[i..]);
        }
    }
    let mut arguments = vec!["-c".to_string(), command, "atlas".to_string()];
    arguments.extend(values);
    arguments
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::process::Command;

    /// Names that try to get out, and ordinary ones that are easily mangled.
    const NAMES: [&str; 16] = [
        "%F;touch pwned;.png",
        "%f;touch pwned;.png",
        "%u;touch pwned;'",
        "%d%n%U;touch pwned;",
        "$(touch pwned).png",
        "`touch pwned`.png",
        "\";touch pwned;\".png",
        "';touch pwned;'.png",
        "a;touch pwned;.png",
        "a&touch pwned&.png",
        "a\ntouch pwned\n.png",
        "${1}$1 $HOME.png",
        "\\\";touch pwned;\\'.png",
        "two  words.jpg",
        "it's.png",
        "Ảnh nền đẹp 100%.JPG",
    ];

    /// Runs `line` for `paths` and returns the arguments that `show` got.
    fn run(line: &str, paths: &[String], dir: &str) -> Vec<String> {
        let first = paths[0].clone();
        let name = first.rsplit('/').next().unwrap().to_string();
        let codes = [
            ('f', vec![first.clone()]),
            ('F', paths.to_vec()),
            ('u', vec![format!("file://{first}")]),
            ('U', paths.iter().map(|p| format!("file://{p}")).collect()),
            ('d', vec![dir.to_string()]),
            ('n', vec![name]),
            ('i', vec![]),
        ];
        let show = "show() { printf '%s\\0' \"$@\"; }; ";
        let mut arguments = shell_arguments(line, &codes);
        arguments[1].insert_str(0, show);
        let out = Command::new("/bin/sh").args(&arguments).current_dir(dir).output().unwrap();
        assert!(out.status.success(), "{line}: {}", String::from_utf8_lossy(&out.stderr));
        assert!(!std::path::Path::new(dir).join("pwned").exists(), "{line} ran a command from {first:?}");
        let text = String::from_utf8(out.stdout).unwrap();
        text.split_terminator('\0').map(String::from).collect()
    }

    #[test]
    fn a_name_is_only_ever_a_name() {
        let dir = std::env::temp_dir().join(format!("atlas-execline-{}", std::process::id()));
        std::fs::create_dir_all(&dir).unwrap();
        let dir = dir.to_str().unwrap().to_string();
        for name in NAMES {
            let path = format!("{dir}/{name}");
            let url = format!("file://{path}");
            let other = format!("{dir}/other.png");
            let one = [path.clone()];
            let two = [path.clone(), other.clone()];
            // Bare, in either quotes, inside a word and in a command substitution.
            for line in ["show %f", "show \"%f\"", "show '%f'", "show %i %f", "show \"$(printf %s %f)\""] {
                assert_eq!(run(line, &one, &dir), one, "{line}");
            }
            assert_eq!(run("show %F", &two, &dir), two);
            assert_eq!(run("for f in %F; do show \"$f\"; done", &two, &dir), two);
            assert_eq!(run("show %u %n %d", &one, &dir), [url.as_str(), name, dir.as_str()]);
            assert_eq!(run("show --file=%f.bak", &one, &dir), [format!("--file={path}.bak")]);
            // The text of another shell.
            for line in ["sh -c \"printf '%s\\\\0' %f\"", "sh -c 'printf %s\\\\0 %f'"] {
                assert_eq!(run(line, &one, &dir), one, "{line}");
            }
        }
        std::fs::remove_dir_all(&dir).unwrap();
    }

    #[test]
    fn leaves_the_rest_of_the_line_alone() {
        let codes = [('f', vec!["/x".to_string()]), ('i', vec![])];
        let command = |line| shell_arguments(line, &codes)[1].clone();
        assert_eq!(command("date +%Y-%m %i \\%f 100%"), "date +%Y-%m  \\%f 100%");
        assert_eq!(command(r#"a "%f" 'b %f'"#), r#"a """${1}""" 'b '"${2}"''"#);
    }
}
