# **X**(C)ross **P**latforn **V**irtual **D**isk Files
## Brief

This is a custom file format to represent a virtual disk that is mounted into a XVFS instance.

## Structure
### Header
| Field              | Data Type    | Description                                                 | Implemented |
|--------------------|--------------|-------------------------------------------------------------|-------------|
| Version            |   uint8      | Byte sized field telling us the version of the XPVD format. | [ x ]       |
| Compression Method |   char[4]    | Compression method ID being used on the data of the disk.   | [ ]         |


### LookUp Table
| | | |
