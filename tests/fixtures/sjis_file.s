.code16
.text
.global _start
_start:
 push %cs
 pop %ds
 mov $name, %dx
 xor %cx, %cx
 mov $0x3c00, %ax
 int $0x21
 jc failed
 mov %ax, %bx
 mov $text, %dx
 mov $7, %cx
 mov $0x4000, %ax
 int $0x21
 jc failed
 cmp $7, %ax
 jne failed
 mov $0x3e00, %ax
 int $0x21
 mov $dir, %dx
 mov $0x3900, %ax
 int $0x21
 jc failed
 mov $child, %dx
 xor %cx, %cx
 mov $0x3c00, %ax
 int $0x21
 jc failed
 mov %ax, %bx
 mov $child_text, %dx
 mov $8, %cx
 mov $0x4000, %ax
 int $0x21
 jc failed
 cmp $8, %ax
 jne failed
 mov $0x3e00, %ax
 int $0x21
 mov $0x4c00, %ax
 int $0x21
failed:
 mov $0x4c01, %ax
 int $0x21
name: .byte 0x82,0xa0,'.','T','X','T',0
text: .ascii "sjis!\r\n"
dir: .byte 0x81,0x5c,0
child: .byte 0x81,0x5c,'\\','C','H','I','L','D','.','T','X','T',0
child_text: .ascii "child!\r\n"
