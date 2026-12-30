---
title: "merge_ls_colors"
section: 1
header: User Manuals
footer: C-Menu Version 0.2.9
author: Bill Waller
date: June 2026
---

# NAME

merge_ls_colors - merge \~/.my_ls_colors into \~/.ls_colors

# SYNOPSIS

merge_ls_colors \[-h\]\[-c\]

# DESCRIPTION

Merge ls_colors is a script that merges your custom ls_colors with color entries 
from the dircolors command, or the file, \~/.ls_colors. This is desirable because 
the ls_colors available in many distributions are incomplete, outdated, and 
don't contain color codes for many popular file types on today's Linux systems. 
The merge_ls_colors script will create a new file, \~/.ls_colors, which contains 
all of your custom color codes, as well as the color codes from the dircolors 
command or your previous \~/.ls_colors.

# OPTIONS

-h display help message
-c force creation of ~/.ls_colors

# COLOR CODES

First, create a file named ~/.my_ls_colors, and add your custom color codes to 
it. The following list contains some example color codes that you may want to 
use in your ~/.my_ls_colors file. The format is simple: 

*.ext;ansi_color_code, 

where *.ext is the file extension and ansi_color code is a standard ANSI color 
code. The codes that start with a 3 are foreground colors, while those that begin with 4 are background colors. 256 color codes are designated by 38;5 and 48;5, followed by a color number between 0 and 256. 24-bit truecolor codes are designated by 38;2 and 48;2, followed by three numbers, each between 0 and 255, which represent the red, green, and blue components of the color.

 Codes and colors are separated by a semicolon.

The three types of ANSI color codes:

16 color 3\[1-7\];4\[1-7\], 9\[1-7\] for (high intensity), and 39, 49 for (default),

256-color 38;5;\[0-255\];48;5;\[0-255\], or

24-bit truecolor 38;2;R;G;B;48;2;R;G;B, where R, G, and B are numbers between 0
and 255 representing the red, green, and blue components of the color
respectively.

You should use 256-color codes whenever possible, since they are supported by most modern Linux terminals.

The sequence, 38;5;45, for example represents a foreground color of cyan, while 48;5;208 represents a background color of orange. The sequence 0;38;5;45 represents a foreground color of cyan with no additional attributes, while 1;38;5;45 represents a foreground color of cyan with bold text.

# ATTRIBUTES

You can also use attributes, designated by a number between 0 and 9. For example, in the description 1;38;5;45, the 1 indicates bold text.

Attributes:

- 1 - bold
- 2 - dim
- 3 - italic
- 4 - underline
- 5 - blink
- 6 - rapid blink (rarely supported)
- 7 - reverse
- 8 - invisible
- 9 - strikethrough

# HOW THE MERGE WORKS

If \~/.ls_colors does not exist, dircolors is used to create it, and \~/.my_ls_colors is merged into the new \~/.ls_colors.

If a key in \~/.my_ls_colors already exists in \~/.ls_colors, the entry from \~/.my_ls_colors will be merged into \~/.ls_colors and the old entry will be removed.

# DATA FILES

A sample my_ls_colors file is included in C-Menu/src/scripts/my_ls_colors. You
can copy it to your home directory with the following command:

```bash
cp C-Menu/src/scripts/my_ls_colors ~/.my_ls_colors
```

or

```bash
cp lf/src/scripts/my_ls_colors ~/.my_ls_colors
```

You can edit ~/my_ls_colors with a text editor. For example:

```bash
nvim ~/.my_ls_colors
```

# HOW TO FIND ANSI 256-COLOR CODES

Use the following command to display a list of all 256 ANSI color codes in your terminal:

```bash
view -L50 -C40 C-Menu/src/work/colors.txt
```

# CAUTION

This script will overwrite \~/.ls_colors with the merged contents of \~/.ls_colors and \~/.my_ls_colors. Absolutely no attempt is made to preserve the original contents of \~/.ls_colors or validate the contents of the resulting \~/.ls_colors. Use at your own risk.

# TO MERGE INTO LS COLORS

To merge your custom ~/.my_ls_colors with the color codes from the dircolors command or \~/.ls_colors, run the following command:

```bash
merge_ls_colors
```

You can force the creation of a new \~/.ls_colors using dircolors, and then merge your custom \~/.my_ls_colors by running the following command:

```bash
merge_ls_colors -c
```

# TO ACTIVATE YOUR NEW LS_COLORS

```bash
source \~/.ls_colors
```

# EXAMPLE MY_LS_COLORS FILE

The following example my_ls_colors file contains some common color codes that you may want to use in your ~/.my_ls_colors file. You can copy it to your home directory with the following command:

From the C-Menu/src/scripts directory, type:

```bash
cp my_ls_colors ~/.my_ls_colors
```

```
*.awk=1;38;2;255;127;0
*.c=1;38;2;255;127;0
*.c++=1;38;2;255;127;0
*.cxx=1;38;2;255;127;0
*.hxx=1;38;5;48
*.clang-format=0;38;5;45
*CMakeLists.txt=0;38;5;45
*.conf=0;38;5;45
*configure=0;38;5;45
*COPYRIGHT=0;38;5;252
*.cpp=1;38;2;255;127;0
*.diff=0;38;5;48
*.flac=0;38;5;208
*.gdb=00;35
*.gitconfig=0;38;5;45
*.gitignore=0;38;5;45
*.go=00;33
*.h=1;38;2;255;127;0
*.h++=1;38;2;255;127;0
*.h264=0;38;5;208
*.hpp=1;38;2;255;127;0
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

# TO CREATE EDITABLE _LS_COLORS from LS_COLORS

```bash
tr ':' '\n' <<< "$LS_COLORS" >_ls_colors
```

```bash
tr ':' '\n' < ~/.ls_colors | grep -v "'" >_ls_colors
```

# COPYRIGHT

Copyright © 2026 Bill Waller.

# LICENSE

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to use,
copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the
Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

# SEE ALSO

C-Menu Menu, Form, Pick, View, RSH, C-Keys

---
```
C-Menu - A User Interface Toolkit
Copyright © Bill Waller 2025, 2026
MIT License
billxwaller@gmail.com
7t5x0xbwlf
```
