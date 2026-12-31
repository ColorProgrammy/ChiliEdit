ChiliEdit v1.10
Made by ColorProgrammy & Rus Joy

A utility that helps edit userdata.ngh in Neighbours from Hell.

Formats
-------
- Custom 128-bit block transform.
- Legacy XOR 0x2F transform.

Usage
-----
Drag and drop a .ngh or .xml file onto ChiliEdit.exe, or run:

  ChiliEdit.exe userdata.ngh
  ChiliEdit.exe userdata.xml

For .ngh input, ChiliEdit tries the retail block transform first and validates
that the result contains userdata XML. If that does not match, it tries the
legacy XOR 0x2F format.

For .xml input, the retail format is produced by default. Retail XML is stored
as UTF-16LE and padded with zero code units to a 256-byte boundary before the
block transform is applied.

To create or decode the old demo/legacy XOR format explicitly, use:

  ChiliEdit.exe --legacy userdata.xml
  ChiliEdit.exe --legacy userdata.ngh

Build
-----
This source is written for Visual C++ 2003 (VC7.1), Win32 x86, C++98.
Run build.bat from a normal command prompt. The script searches VS71COMNTOOLS
and common Visual Studio .NET 2003 installation locations. It can also be run
from an already initialized Visual C++ 2003 command prompt.

Notes
-----
The Neighbours from Hell game and its assets are the property of their
respective rights holders. This program is intended for editing personal save
files and educational/research purposes.

Credits
-------
Developer: Ronghul
Analysis, prototyping and assistance: Rus Joy
Publisher: NFH Team
