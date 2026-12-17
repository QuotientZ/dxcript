import os

def dump_code(directory='.', output_file='project_dump.md'):
    # Folders to completely skip traversal
    ignore_dirs = {
        # Version control & IDEs
        '.git', '.vscode', '.idea', '.gradle',
        
        # Build artifacts & binaries
        'build', 'bin', 'out', 'target', 'CMakeFiles', 'CMakeScripts',
        'x64', 'Release', 'Debug',
        
        # Runtime, cache & logs
        'run', 'crash-reports', 'logs', 'saves', 'resourcepacks', 
        'assets', 'natives',
        
        # Python / external dependencies
        'python', '__pycache__', 'external'
    }

    # Only include programming source/header files and build scripts
    valid_extensions = {
        '.java', '.cpp', '.h', '.hpp', '.c', '.gradle'
    }

    # Explicit filenames or patterns to ignore
    ignore_files = {
        output_file,
        'gradlew.bat',
        'gradlew',
        'CMakeCache.txt',
        'cmake_install.cmake'
    }

    with open(output_file, 'w', encoding='utf-8') as out:
        for root, dirs, files in os.walk(directory):
            # Prune directory search tree in-place
            dirs[:] = [
                d for d in dirs 
                if d not in ignore_dirs 
                and not d.endswith('.dir')
            ]

            for file in sorted(files):
                # Skip explicit ignores, markdown dumps, and general license/doc text
                if file in ignore_files or file.endswith('.md'):
                    continue

                # Ignore all standalone root/doc text files (CREDITS, LICENSE, README, changelogs)
                name_upper = file.upper()
                if (
                    name_upper.startswith('LICENSE') or 
                    name_upper.startswith('CREDITS') or 
                    name_upper.startswith('README') or 
                    name_upper.startswith('CHANGELOG')
                ):
                    continue

                if any(file.endswith(ext) for ext in valid_extensions):
                    file_path = os.path.join(root, file)
                    normalized_path = file_path.replace('\\', '/')

                    # Tag markdown code block with appropriate language
                    ext = os.path.splitext(file)[1].lstrip('.')
                    lang_map = {
                        'java': 'java',
                        'cpp': 'cpp',
                        'c': 'c',
                        'h': 'cpp',
                        'hpp': 'cpp',
                        'gradle': 'groovy'
                    }
                    lang = lang_map.get(ext, '')

                    out.write(f"\n## File: `{normalized_path}`\n\n```{lang}\n")
                    try:
                        with open(file_path, 'r', encoding='utf-8', errors='replace') as f:
                            out.write(f.read())
                    except Exception as e:
                        out.write(f"// Error reading file: {e}")
                    out.write("\n```\n---\n")

if __name__ == '__main__':
    dump_code(output_file='project_dump_clean.md')