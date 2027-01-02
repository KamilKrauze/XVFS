# **X** **P**latforn **V**irtual **D**isk Files
## Brief

This is a custom file format to represent a virtual disk that is mounted into a XVFS instance.

## Structure
### Header
| Field              | Data Type    | Description                                                 | Functional  |
|--------------------|--------------|-------------------------------------------------------------|-------------|
| Version            | uint8        | Byte sized field telling us the version of the XPVD format. | Yes         |
| Creation Date      | uint64       | Date of when this file has been made.                       | Yes         |
| Compression Method | uchar[8]     | Compression method ID being used on the data of the disk.   | No          |

---

The look up table information should be written in this exact order.

### Look Up Table
| Field              | Data Type        | Description                                                 | Functional  |
|--------------------|------------------|-------------------------------------------------------------|-------------|
| TotalBytes         | uint64           | Total bytes size of the entire lookup table                 | Yes         |
| NumberOfEntries    | uint64           | Total of entries in this look-up                            | Yes         |
| Entries            | LookUpEntry[]    | Entries of look up paths                                    | Yes         |


Strings are always backed by length uint64 bytes first then string bytes.
> E.g
> 6Hello (not byte-representation, but you should get the idea.)

### Look Up Entry
| Field              | Data Type    | Description                                                               | Functional  |
|--------------------|--------------|---------------------------------------------------------------------------|-------------|
| PathLength         | uint64       | Length of the path name.                                                  | Yes         |
| Path               | uchar[]      | Path to file + file_name (if any).                                        | Yes         |
| StorageClass       | uint8 (Enum) | Dictates whether it is a file or directory.                               | Yes         |
| DataLocation       | uint64       | Location in bytes in file after 0 byte starts after look up table bytes.  | Yes         |
| Size               | uint64       | Size of data in bytes                                                     | Yes         |

---
