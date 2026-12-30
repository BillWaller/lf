![merge_ls_colors](../screenshots/C-Menu_ls_colors_hdr.png)
Merge ls_colors is a script that merges your custom ls_colors with color entries from the dircolors command, or the file, ~/.ls_colors. This is desirable because the ls_colors available in many distributions are incomplete, outdated, and don't contain color codes for many popular file types on today's Linux systems. The merge_ls_colors script will create a new file, ~/.ls_colors, which contains all of your custom color codes, as well as the color codes from the dircolors command or your previous ~/.ls_colors.

First, create a file named ~/.my_ls_colors, and add your custom color codes to it. The following list contains some example color codes that you may want to use in your ~/.my_ls_colors file. The format is simple, *.ext;ansi_color_code, where *.ext is the file extension and ansi_color code is a standard ANSI color code.

In this example below, the particular type of ANSI color code used is the 256-color code, which is supported by most modern Linux terminals. The color codes are separated by a semicolon. Those beginning with 38 are foreground colors, and those beginning with 48 are background colors.

The sequence, 38;5;45, for example represents a foreground color of cyan, while 48;5;208 represents a background color of orange. The sequence 0;38;5;45 represents a foreground color of cyan with no additional attributes, while 1;38;5;45 represents a foreground color of cyan with bold text.

On the left below is the file C-Menu/scripts/colors.txt, and on the right, an
image of ~/.my_ls_colors in View. A text .ls_colors that can be clipped appears at the end of this document.

![ls_colors](../screenshots/color_chart2.png)

A few examples of color codes that you may want to add to your ~/.my_ls_colors
are provided in C-Menu/src/scripts/my_ls_colors. You can copy it to your home
directory as follows:

```bash
cp C-Menu/src/scripts/my_ls_colors ~/.my_ls_colors
```

You can edit ~/my_ls_colors with a text editor. For example:

```bash
nvim ~/.my_ls_colors
```

If you haven't memorized the ANSI color codes, you can refer to the color chart above, or you can use the following command to display a list of all 256 ANSI color codes in your terminal:

```bash
view -L50 -C40 C-Menu/src/work/colors.txt
```

## Merging ls_colors

While merging, duplicate color codes will be removed, with the codes from
~./my_ls_colors taking precedence over the codes from the dircolors command or ~/.ls_colors.

To merge your custom ~/.my_ls_colors with the color codes from the dircolors command or ~/.ls_colors, run the following command:

```bash
C-Menu/src/scripts/merge_ls_colors
```
Then:

```bash
source ~/.ls_colors
```

---

## Text .my_ls_colors

```
*.avi=0;38;5;208
*.awk=00;33
*.c=00;33
*.c++=0;38;5;48
*.clang-format=0;38;5;45
*CMakeLists.txt=0;38;5;45
*.conf=0;38;5;45
*configure=0;38;5;45
*COPYRIGHT=0;38;5;252
*.cpp=00;33
*.diff=0;38;5;48
*.flac=0;38;5;208
*.gdb=00;35
*.gitconfig=0;38;5;45
*.gitignore=0;38;5;45
*.go=00;33
*.h=00;33
*.h++=0;38;5;48
*.h264=0;38;5;208
*.hpp=00;33
*.html=0;38;5;202
*.css=0;38;5;45
*.idx=00;36
*.ignore=0;38;5;45
*INSTALL=0;38;5;16;48;5;166
*INSTALL.md=0;38;5;16;48;5;166
*INSTALL.txt=0;38;5;16;48;5;166
*.java=0;38;5;48
*.jpeg=0;38;5;208
*.jpg=0;38;5;208
*.json=0;38;5;45
*LICENSE=0;38;5;252
*Makefile=0;38;5;45
*.md=00;35
*.mpeg=0;38;5;208
*package-lock.json=0;38;5;248
*README=0;38;5;16;48;5;166
*README.md=0;38;5;16;48;5;166
*README.txt=0;38;5;16;48;5;166
*.rs=00;33
*.sh=00;33
*.tiff=0;38;5;208
*.toml=0;38;5;45
*.ttf=0;38;5;208
*.yaml=0;38;5;45
*.zig=00;33
*.zip=4;38;5;203
```

```
C-Menu - A User Interface Toolkit
Copyright © Bill Waller 2025, 2026
MIT License
billxwaller@gmail.com
7t5x0xbwlf
```
