.code16
.text
.global _start
_start:
 push %cs
 pop %ds
 mov $name,%dx
 mov $1,%cx
 mov $0x4301,%ax
 int $0x21
 jc failed
 mov $0x4c00,%ax
 int $0x21
failed:
 mov $0x4c01,%ax
 int $0x21
name: .asciz "SAMPLE.TXT"
