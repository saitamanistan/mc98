.code16
.text
.global _start
_start:
 push %cs
 pop %ds
 mov $299, %si
next_file:
 call create_file
 jc failed
 call increment
 dec %si
 jnz next_file
 cmpb $'1', 0x82
 jne done
 call create_file
 jc failed
done:
 mov $message, %dx
 mov $0x0900, %ax
 int $0x21
 mov $0x4c00, %ax
 int $0x21
failed:
 mov $0x4c01, %ax
 int $0x21
create_file:
 mov $name, %dx
 xor %cx, %cx
 mov $0x3c00, %ax
 int $0x21
 jc return_file
 mov %ax, %bx
 mov $0x3e00, %ax
 int $0x21
return_file:
 ret
increment:
 incb name+3
 cmpb $'9', name+3
 jbe inc_done
 movb $'0', name+3
 incb name+2
 cmpb $'9', name+2
 jbe inc_done
 movb $'0', name+2
 incb name+1
inc_done:
 ret
name: .asciz "F000.TXT"
message: .ascii "FIXTURE_READY$"
