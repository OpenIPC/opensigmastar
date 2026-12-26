SECTIONS {
    /DISCARD/ : {
        *(.discard)
        *(.discard.*)
        *(.eh_frame)
    }
    .ARM.exidx : {
        *(.ARM.exidx)
        *(.ARM.exidx.*)
    }
    .ARM.extab : {
        *(.ARM.extab)
        *(.ARM.extab.*)
    }
    .bss : {
        *(.bss .bss.[0-9a-zA-Z_]*)
        *(.bss..L*)
    }
    .data : {
        *(.data .data.[0-9a-zA-Z_]*)
        *(.data..L*)
    }
    .rodata : {
        *(.rodata.._start)
        *(.rodata .rodata.[0-9a-zA-Z_]*)
        *(.rodata..L*)
        *(.rodata.._end)
    }
    .text : {
        *(.text.._start)
        *(.text .text.[0-9a-zA-Z_]*)
        *(.text.._end)
    }
    .text.unlikely : {
        *(.text.unlikely .text.unlikely.[0-9a-zA-Z_]*)
    }
    .modinfo : {
        KEEP(*(.modinfo))
    }
    __param : {
        KEEP(*(__param))
    }
    .pv_table : {
        KEEP(*(.pv_table))
    }
}
SECTIONS {
    __ksymtab : {
        KEEP(*(SORT(___ksymtab+*)))
    }
    __ksymtab_gpl : {
        KEEP(*(SORT(___ksymtab_gpl+*)))
    }
}
