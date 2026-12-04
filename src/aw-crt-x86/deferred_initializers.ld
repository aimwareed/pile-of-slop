SECTIONS
{
  .awcrt ALIGN(__section_alignment__) :
  {
    aw_ctors_begin = .;
    /* CMake's Windows objects end in .obj, including archive members.
       MinGW's runtime objects keep their own constructors in the default table. */
    KEEP(*.obj(.ctors))
    KEEP(*.obj(.ctor))
    KEEP(*.obj(SORT(.ctors.*)))
    aw_ctors_end = .;
  }
}
INSERT AFTER .rdata;
