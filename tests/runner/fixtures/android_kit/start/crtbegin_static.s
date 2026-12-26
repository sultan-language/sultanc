# The start object of a static program: runs the constructor array it begins
# and crtend_android.o ends, then main. crtbegin_static.o is this file.
	.section .init_array, "aw", @init_array
	.balign 8
constructors:
	.quad -1
	.text
	.globl _start
	.type _start, @function
_start:
	xorl %ebp, %ebp
	movq %rsp, %r12
	andq $-16, %rsp
	leaq constructors+8(%rip), %rbx
1:	movq (%rbx), %rax
	testq %rax, %rax
	je 2f
	call *%rax
	addq $8, %rbx
	jmp 1b
2:	movl (%r12), %edi
	leaq 8(%r12), %rsi
	call main
	movl %eax, %edi
	movl $231, %eax
	syscall
	.section .note.GNU-stack, "", @progbits
