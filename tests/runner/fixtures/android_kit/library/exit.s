# The one function of libc.a.
	.text
	.globl exit
	.type exit, @function
exit:	movl $231, %eax
	syscall
	.section .note.GNU-stack, "", @progbits
