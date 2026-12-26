# The end of the constructor array. crtend_android.o is this file.
	.section .init_array, "aw", @init_array
	.balign 8
constructors_end:
	.quad 0
	.section .note.GNU-stack, "", @progbits
