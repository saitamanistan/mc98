/* Tiny DOS test editor: append "edited" to the filename in the command tail. */
.code16
.text
.global _start
_start:
 push %cs
 pop %ds
 mov $0x81, %si
skip_space:
 lodsb
 cmp $' ', %al
 je skip_space
 mov $path, %di
copy_path:
 cmp $13, %al
 je open_file
 cmp $' ', %al
 je open_file
 stosb
 lodsb
 jmp copy_path
open_file:
 movb $0, (%di)
 mov $path, %dx
 mov $0x3d02, %ax
 int $0x21
 jc failed
 mov %ax, %bx
 xor %cx, %cx
 xor %dx, %dx
 mov $0x4202, %ax
 int $0x21
 jc failed
 mov $content, %dx
 mov $8, %cx
 mov $0x4000, %ax
 int $0x21
 jc failed
 cmp $8, %ax
 jne failed
 mov $0x3e00, %ax
 int $0x21
 jc failed
 mov $0x4c00, %ax
 int $0x21
failed:
 mov $0x4c01, %ax
 int $0x21
content: .ascii "edited\r\n"
path: .space 128
