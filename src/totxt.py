from pathlib import Path


SOURCE_DIR = Path(__file__).resolve().parent
ROOT_DIR = SOURCE_DIR.parent
OUTPUT_DIR = ROOT_DIR / "txt"


def convert_cpp_h_to_txt() -> None:
    """Copy C++ sources to txt/ with only printable ASCII characters."""
    OUTPUT_DIR.mkdir(exist_ok=True)

    source_files = sorted(SOURCE_DIR.glob("*.cpp")) + sorted(SOURCE_DIR.glob("*.h"))
    if not source_files:
        print(f"No .cpp or .h files found in {SOURCE_DIR}")
        return

    for source_path in source_files:
        output_path = OUTPUT_DIR / f"{source_path.stem}.txt"

        try:
            content = source_path.read_text(encoding="utf-8", errors="ignore")
            filtered_content = "".join(
                char
                for char in content
                if (32 <= ord(char) <= 126) or char in "\n\r\t"
            )
            output_path.write_text(filtered_content, encoding="utf-8")
            print(f"Copied: {source_path.name} -> txt/{output_path.name}")
        except OSError as exc:
            print(f"Failed to process {source_path.name}: {exc}")

    print(f"\nProcessed files: {len(source_files)}")


if __name__ == "__main__":
    convert_cpp_h_to_txt()
