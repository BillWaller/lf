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

# HOW TO USE

First, create a file named ~/.my_ls_colors, and add your custom color codes to 
it. The following list contains some example color codes that you may want to 
use in your ~/.my_ls_colors file. The format is simple, *.ext;ansi_color_code, 
where *.ext is the file extension and ansi_color code is a standard ANSI color 
code.

In the examples, the particular type of ANSI color code used is the 256-color code, which is supported by most modern Linux terminals. The color codes are separated by a semicolon. Those beginning with 38 are foreground colors, and those beginning with 48 are background colors.

The sequence, 38;5;45, for example represents a foreground color of cyan, while 48;5;208 represents a background color of orange. The sequence 0;38;5;45 represents a foreground color of cyan with no additional attributes, while 1;38;5;45 represents a foreground color of cyan with bold text.

If \~/.ls_colors does not exist, dircolors creates it, and \~/.my_ls_colors is merged with \~/.ls_colors into \~/.ls_colors

If a key in \~/.my_ls_colors already exists in \~/.ls_colors, the entry from \~/.my_ls_colors will be used in the merged \~/.ls_colors

WARNING: This script will overwrite \~/.ls_colors with the merged contents of \~/.ls_colors and \~/.my_ls_colors. Absolutely no attempt is made to preserve the original contents of \~/.ls_colors or validate the contents of the resulting \~/.ls_colors. Use at your own risk.

A sample my_ls_colors file is included in C-Menu/src/scripts/my_ls_colors. You
can copy it to your home directory with the following command:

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

## MERGING LS COLORS

While merging, duplicate color codes will be removed, with the codes from
~./my_ls_colors taking precedence over the codes from the dircolors command or \~/.ls_colors.

To merge your custom ~/.my_ls_colors with the color codes from the dircolors command or \~/.ls_colors, run the following command:

```bash
merge_ls_colors
```

If you want to force the creation of \~/.ls_colors using dircolors, and then
merge your custom \~/.my_ls_colors, run the following command:

```bash
merge_ls_colors -c
```

To merge your custom ~/.my_ls_colors with \~/.ls_colors with the default dircolors and place the
results in ~/.ls_colors, run the following command:

```bash
source \~/.ls_colors
```

# EXAMPLE MY LS COLORS FILE


```
*.avi=0;38;5;208
*.awk=00;33
*.c=00;33
*.c++=0;38;5;48
*CMakeLists.txt=0;38;5;45
*.conf=0;38;5;45
*configure=0;38;5;45
*.cpp=00;33
*.diff=0;38;5;48
*.gitconfig=0;38;5;45
*.gitignore=0;38;5;45
*.go=00;33
*.h=00;33
*.h++=0;38;5;48
*.hpp=00;33
*.html=0;38;5;202
*.css=0;38;5;45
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
*README=0;38;5;16;48;5;166
*README.md=0;38;5;16;48;5;166
*README.txt=0;38;5;16;48;5;166
*.rs=00;33
*.sh=00;33
*.toml=0;38;5;45
*.yaml=0;38;5;45
*.zig=00;33
*.zip=4;38;5;203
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

```
C-Menu - A User Interface Toolkit
Copyright © Bill Waller 2025, 2026
MIT License
billxwaller@gmail.com
7t5x0xbwlf
```
