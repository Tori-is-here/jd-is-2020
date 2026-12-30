MEMORY
{
    text : origin = $ORIGIN
}

SECTIONS
{
    GROUP:
    {
        $SECTIONS
        .stack ALIGN(0x100):{}
    } > text

    _stack_end = $LAST_SECTION_SYMBOL + SIZEOF($LAST_SECTION_NAME);
    _stack_addr = (_stack_end + $STACKSIZE + 0x7) & ~0x7;
    _db_stack_addr = (_stack_addr + 0x2000);
    _db_stack_end = _stack_addr;
	/* The tree's GetCount is merged with this function, which already has one
	   label in symbols.txt */
	GetCount__Q26engine8TreeRootCFv = GXGetTexObjUserData;
	/* The same for the Grow of two lists in the handle table and two in CameraModifier.cpp, until DiscFile.cpp is linked */
	"Grow__Q26engine13VectorBase<l>FUlUll" = "Grow__Q26engine14VectorBase<Ul>FUlUll";
	"Grow__Q26engine37VectorBase<PQ26engine13ObjectFactory>FUlUll" = "Grow__Q26engine14VectorBase<Ul>FUlUll";
	"Grow__Q26engine84VectorBase<PFPCQ26engine23CameraModifier_TemplatePQ26engine20CameraModifierValues_v>FUlUll" = "Grow__Q26engine14VectorBase<Ul>FUlUll";
	"Grow__Q26engine75VectorBase<PFPCQ26engine14CameraModifierPQ26engine20CameraModifierValues_v>FUlUll" = "Grow__Q26engine14VectorBase<Ul>FUlUll";
    "Grow__Q26engine37VectorBase<Q26engine14LocalisationId>FUlUll" = "Grow__Q26engine14VectorBase<Ul>FUlUll";
    "Grow__Q26engine38VectorBase<Q26engine15ObjectReference>FUlUll" = "Grow__Q26engine14VectorBase<Ul>FUlUll";
    "__cl__Q36engine77Map<Q26engine15ObjectReference,Q26engine34Vector<Q26engine15ObjectReference>>6GetKeyCFRCQ26engine78Pair<Q26engine15ObjectReference,Q26engine34Vector<Q26engine15ObjectReference>>" = "__cl__Q36engine32Map<Ul,Q36engine4Path9Directory>6GetKeyCFRCQ26engine33Pair<Ul,Q36engine4Path9Directory>";
    __ArenaLo = (_db_stack_addr + 0xf) & ~0xf;
    __ArenaHi = $ARENAHI;
}

FORCEACTIVE
{
    $FORCEACTIVE
}
