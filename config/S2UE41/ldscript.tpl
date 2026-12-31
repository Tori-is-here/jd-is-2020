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
	"Grow__Q26engine13VectorBase<l>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
	"Grow__Q26engine37VectorBase<PQ26engine13ObjectFactory>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
	"Grow__Q26engine84VectorBase<PFPCQ26engine23CameraModifier_TemplatePQ26engine20CameraModifierValues_v>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
	"Grow__Q26engine75VectorBase<PFPCQ26engine14CameraModifierPQ26engine20CameraModifierValues_v>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine37VectorBase<Q26engine14LocalisationId>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine38VectorBase<Q26engine15ObjectReference>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "__cl__Q36engine77Map<Q26engine15ObjectReference,Q26engine34Vector<Q26engine15ObjectReference>>6GetKeyCFRCQ26engine78Pair<Q26engine15ObjectReference,Q26engine34Vector<Q26engine15ObjectReference>>" = "__cl__Q36engine32Map<Ul,Q36engine4Path9Directory>6GetKeyCFRCQ26engine33Pair<Ul,Q36engine4Path9Directory>";
    "Serialize__Q26engine23FontEffectList_TemplateFRQ26engine10SerializerUl" = "Serialize__Q26engine32AFXPostProcessComponent_TemplateFRQ26engine10SerializerUl";
    "__cl__Q36engine25Map<Ul,Q26engine7String8>6GetKeyCFRCQ26engine26Pair<Ul,Q26engine7String8>" = "__cl__Q36engine32Map<Ul,Q36engine4Path9Directory>6GetKeyCFRCQ26engine33Pair<Ul,Q36engine4Path9Directory>";
    "IsLess__Q26engine25Map<Ul,Q26engine7String8>CFRCUlPCQ26engine52TreeValueNode<Q26engine26Pair<Ul,Q26engine7String8>>" = "IsLess__Q26engine32Map<Ul,Q36engine4Path9Directory>CFRCUlPCQ26engine59TreeValueNode<Q26engine33Pair<Ul,Q36engine4Path9Directory>>";
    "__mm__Q36engine25Map<Ul,Q26engine7String8>8IteratorFv" = "__mm__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorFv";
    "__ml__Q36engine25Map<Ul,Q26engine7String8>8IteratorCFv" = "__ml__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorCFv";
    "IsLess__Q26engine25Map<Ul,Q26engine7String8>CFRCUlRCUl" = "IsLess__Q26engine32Map<Ul,Q36engine4Path9Directory>CFRCUlRCUl";
    /* Merged with a function of the HOME menu that does the same. Its own file is not written yet */
    "GetTypeName__Q26engine14SerializedVec4Fv" = "update__Q310homebutton3gui9ComponentFiPC10KPADStatusffPv";
    "Grow__Q26engine37VectorBase<PQ26engine13PleoComponent>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "GetSize__Q26engine15FileVideoStreamFv" = "GetElementStart__Q29mkvparser7ClusterCFv";
    "GetSize__Q26engine17LoadedVideoStreamFv" = "GetElementStart__Q29mkvparser7ClusterCFv";
    "GetSize__Q26engine16CacheVideoStreamFv" = "GetElementStart__Q29mkvparser7ClusterCFv";
    "Grow__Q26engine36VectorBase<PQ26engine12VideoChannel>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine37VectorBase<PQ26engine13VideoConsumer>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Unk18__Q26engine11SoundStreamFv" = "Unk14__Q26engine11SoundStreamFv";
    "Unk1C__Q26engine11SoundStreamFv" = "Unk14__Q26engine11SoundStreamFv";
    "__cl__Q36engine66Map<Q36engine20BrickProviderLibrary3Key,PQ26engine13BrickProvider>6GetKeyCFRCQ26engine67Pair<Q36engine20BrickProviderLibrary3Key,PQ26engine13BrickProvider>" = "__cl__Q36engine32Map<Ul,Q36engine4Path9Directory>6GetKeyCFRCQ26engine33Pair<Ul,Q36engine4Path9Directory>";
    "__mm__Q36engine66Map<Q36engine20BrickProviderLibrary3Key,PQ26engine13BrickProvider>8IteratorFv" = "__mm__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorFv";
    "__ml__Q36engine66Map<Q36engine20BrickProviderLibrary3Key,PQ26engine13BrickProvider>8IteratorCFv" = "__ml__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorCFv";
	"Grow__Q26engine31VectorBase<PQ26engine8Playable>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
	"Serialize__Q26engine18EventBrickProviderFRQ26engine10SerializerUl" = "Serialize__Q26engine32CameraSettingsComponent_TemplateFRQ26engine10SerializerUl";
    "Grow__Q26engine28VectorBase<PQ26engine5Brick>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
	"GetLength__Q26engine4TapeCFv" = "GetUnk30__Q26engine13OnlineAdapterFv";
    "__dt__Q26engine81Pair<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>Fv" = "__dt__Q26engine21BezierCurveFloatMultiFv";
    "__cl__Q36engine80Map<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>6GetKeyCFRCQ26engine81Pair<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>" = "__cl__Q36engine32Map<Ul,Q36engine4Path9Directory>6GetKeyCFRCQ26engine33Pair<Ul,Q36engine4Path9Directory>";
    "IsLess__Q26engine80Map<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>CFRCQ26engine15ObjectReferencePCQ26engine107TreeValueNode<Q26engine81Pair<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>>" = "IsLess__Q26engine32Map<Ul,Q36engine4Path9Directory>CFRCUlPCQ26engine59TreeValueNode<Q26engine33Pair<Ul,Q36engine4Path9Directory>>";
    "__mm__Q36engine80Map<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>8IteratorFv" = "__mm__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorFv";
    "__ml__Q36engine80Map<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>8IteratorCFv" = "__ml__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorCFv";
    "IsLess__Q26engine80Map<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>CFRCQ26engine15ObjectReferenceRCQ26engine15ObjectReference" = "IsLess__Q26engine32Map<Ul,Q36engine4Path9Directory>CFRCUlRCUl";
    "Allocate__Q26engine130Allocator<Q26engine107TreeValueNode<Q26engine81Pair<Q26engine15ObjectReference,Q26engine37Vector<Q36engine12TapeRegistry5Entry>>>>FUlPCvl" = "Allocate__Q26engine94Allocator<Q26engine72TreeValueNode<Q26engine46Pair<Q26engine7String8,PQ26engine10CachedFile>>>FUlPCvl";
    "Grow__Q26engine34VectorBase<PQ26engine10TapePlayer>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
	"RemoveAt__Q26engine27VectorBase<PQ26engine4Clip>FUl" = "RemoveAt__Q26engine38VectorBase<PQ26engine14ActorComponent>FUl";
	"Grow__Q26engine27VectorBase<PQ26engine4Clip>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
	"RemoveAt__Q26engine32VectorBase<PQ26engine9TapeTrack>FUl" = "RemoveAt__Q26engine38VectorBase<PQ26engine14ActorComponent>FUl";
	"Grow__Q26engine32VectorBase<PQ26engine9TapeTrack>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
	"RemoveAt__Q26engine39VectorBase<PQ26engine15TapeUnk6671DFCF>FUl" = "RemoveAt__Q26engine38VectorBase<PQ26engine14ActorComponent>FUl";
	"Grow__Q26engine39VectorBase<PQ26engine15TapeUnk6671DFCF>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine28VectorBase<PQ26engine5Actor>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "__dt__Q26engine24Vector<PQ26engine5Actor>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "DestroyPlayer__Q26engine13AnimationClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine9ColorClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine6FXClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine17GameplayEventClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine10MarkerClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine31MaterialGraphicDiffuseAlphaClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine31MaterialGraphicDiffuseColorClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine30MaterialGraphicEnableLayerClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine33MaterialGraphicUVAnimRotationClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine29MaterialGraphicUVRotationClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine26MaterialGraphicUVScaleClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine27MaterialGraphicUVScrollClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine32MaterialGraphicUVTranslationClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine9PivotClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine14ProportionClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine12RotationClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine8SizeClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "SerializeMembers__Q26engine8SizeClipFRQ26engine10SerializerUl" = "SerializeMembers__Q26engine14ProportionClipFRQ26engine10SerializerUl";
    "DestroyPlayer__Q26engine9ScaleClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine12SoundSetClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine14SpawnActorClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine16TapeLauncherClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine17TapeReferenceClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine8TextClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "DestroyPlayer__Q26engine15TranslationClipFPQ26engine10ClipPlayer" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "__mm__Q36engine48Map<Q26engine10ObjectPath,Q26engine10ObjectPath>8IteratorFv" = "__mm__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorFv";
    "__ml__Q36engine48Map<Q26engine10ObjectPath,Q26engine10ObjectPath>8IteratorCFv" = "__ml__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorCFv";
    "__ct__Q36engine48Map<Q26engine10ObjectPath,Q26engine10ObjectPath>8IteratorFRCQ36engine48Map<Q26engine10ObjectPath,Q26engine10ObjectPath>8Iterator" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__cl__Q36engine48Map<Q26engine10ObjectPath,Q26engine10ObjectPath>6GetKeyCFRCQ26engine49Pair<Q26engine10ObjectPath,Q26engine10ObjectPath>" = "__cl__Q36engine32Map<Ul,Q36engine4Path9Directory>6GetKeyCFRCQ26engine33Pair<Ul,Q36engine4Path9Directory>";
    "__ct__Q26engine15ObjectReferenceFRCQ26engine15ObjectReference" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "SetScene__Q26engine18SoundSetClipPlayerFPQ26engine5Scene" = "GXInitTexObjTlut";
    "GetClassId__Q26engine14SpawnActorClipCFv" = "GetClipId__Q26engine20SpawnActorClipPlayerCFv";
    "GetPlayerId__Q26engine14SpawnActorClipCFv" = "GetClassId__Q26engine20SpawnActorClipPlayerCFv";
    "Clear__Q26engine6HandleFv" = "__ct__Q26engine16TextureReferenceFv";
    "__ct__Q26engine6HandleFv" = "__ct__Q26engine16TextureReferenceFv";
    "__ct__Q26engine6HandleFRCQ26engine6Handle" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__ct__Q26engine15ObjectReferenceFv" = "__ct__Q26engine16TextureReferenceFv";
    "__ct__Q26engine14ActorReferenceFRCQ26engine15ObjectReference" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__dt__Q26engine10Vector<Ux>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "__ct__Q26engine8StringIdFRCQ26engine8StringId" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__ct__Q26engine35VectorData<Q26engine12InputControl>Fv" = "__ct__Q26engine16TextureReferenceFv";
    "__ct__Q26engine39VectorData<Q26engine16InputCombination>Fv" = "__ct__Q26engine16TextureReferenceFv";
    "__ct__Q36engine14VectorBase<Ul>8IteratorFRCQ36engine14VectorBase<Ul>8Iterator" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__cl__Q26engine8IsIdLessCFRCUlRCUl" = "IsLess__Q26engine32Map<Ul,Q36engine4Path9Directory>CFRCUlRCUl";
    "__ct__Q26engine16IteratorBase<Ul>FRCQ26engine16IteratorBase<Ul>" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__as__Q36engine14VectorBase<Ul>8IteratorFRCQ36engine14VectorBase<Ul>8Iterator" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__as__Q26engine16IteratorBase<Ul>FRCQ26engine16IteratorBase<Ul>" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "Serialize__Q26engine21InputDevices_TemplateFRQ26engine10SerializerUl" = "Serialize__Q26engine32AFXPostProcessComponent_TemplateFRQ26engine10SerializerUl";
    "RemoveAt__Q26engine35VectorBase<PQ26engine11InputAction>FUl" = "RemoveAt__Q26engine38VectorBase<PQ26engine14ActorComponent>FUl";
    "Grow__Q26engine35VectorBase<PQ26engine11InputAction>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Serialize__Q26engine19InputAction9ED03AF7FRQ26engine10SerializerUl" = "Serialize__Q26engine29FixedCameraComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine19InputActionC806D517FRQ26engine10SerializerUl" = "Serialize__Q26engine29FixedCameraComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine19InputAction7C26B061FRQ26engine10SerializerUl" = "Serialize__Q26engine29FixedCameraComponent_TemplateFRQ26engine10SerializerUl";
    "Delete__Q26engine11TaskManagerFPQ26engine4Task" = "DestroyPlayer__Q26engine9AlphaClipFPQ26engine10ClipPlayer";
    "__ct__Q26engine34Vector<Q36engine6Config9NamedPath>Fv" = "Init__Q26engine42VectorBase<Q36engine13ObjectFactory5Entry>Fv";
    "__ct__Q26engine32Vector<Q36engine6Config7PathSet>Fv" = "Init__Q26engine42VectorBase<Q36engine13ObjectFactory5Entry>Fv";
    "Grow__Q26engine32VectorBase<PQ26engine9Updatable>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine37VectorBase<PQ26engine13VoiceInstance>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine37VectorBase<PQ26engine13SoundInstance>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine37VectorBase<PQ26engine13SoundCategory>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "__cl__Q36engine53Map<Q26engine11SoundHandle,PQ26engine13SoundInstance>6GetKeyCFRCQ26engine54Pair<Q26engine11SoundHandle,PQ26engine13SoundInstance>" = "__cl__Q36engine32Map<Ul,Q36engine4Path9Directory>6GetKeyCFRCQ26engine33Pair<Ul,Q36engine4Path9Directory>";
    "__mm__Q36engine53Map<Q26engine11SoundHandle,PQ26engine13SoundInstance>8IteratorFv" = "__mm__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorFv";
    "__ml__Q36engine53Map<Q26engine11SoundHandle,PQ26engine13SoundInstance>8IteratorCFv" = "__ml__Q36engine32Map<Ul,Q36engine4Path9Directory>8IteratorCFv";
    "__ct__Q26engine12SoundMarkersFPCvUl" = "__ct__Q212videodecoder13ConsumerQueryFiPCv";
    "__ct__Q26engine10SoundTextsFPCvUl" = "__ct__Q212videodecoder13ConsumerQueryFiPCv";
    "__dt__Q26engine12SoundMarkersFv" = "__dt__Q26engine11SoundSourceFv";
    "__dt__Q26engine10SoundTextsFv" = "__dt__Q26engine11SoundSourceFv";
    "GetTypeName__Q26engine18MusicPart_TemplateFv" = "update__Q310homebutton3gui9ComponentFiPC10KPADStatusffPv";
    "Print__6engineFPCce" = "__DSP_debug_printf";
    "Grow__Q26engine40VectorBase<PQ26engine16MusicTrackPlayer>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine42VectorBase<PQ26engine18SoundSetClipPlayer>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "OnUpdated__Q26engine14MusicSetPlayerFv" = "onMove__Q310homebutton3gui9ComponentFff";
    "GetTypeName__Q26engine10MusicTrackFv" = "update__Q310homebutton3gui9ComponentFiPC10KPADStatusffPv";
    "__dt__Q26engine10Vector<Ul>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "__dt__Q26engine26Vector<Q26engine8MusicBar>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "Unk354784__Q26engine11MusicStreamFv" = "IsClosed__Q26engine16MusicTrackStreamFv";
    "GetReadThread__Q26engine12SoundAdapterFv" = "GXGetTexObjUserData";
    "SetThread__Q26engine19BufferedSoundReaderFPQ26engine15SoundReadThread" = "SetSilent__Q26engine13SystemAdapterFl";
    "Grow__Q26engine38VectorBase<PQ26engine14MusicSetPlayer>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine39VectorBase<PQ26engine15MusicTrackStart>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "GetType__Q26engine13SoundResourceFv" = "GetType__Q26engine5SceneCFv";
    "Grow__Q26engine43VectorBase<Q36engine10MusicTrack9Signature>FUlUll" = "Grow__Q26engine46VectorBase<Q36engine10ActorInput11Description>FUlUll";
    "Grow__Q26engine30VectorBase<Q26engine8TapeBeat>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "__dt__Q26engine39Vector<Q36engine10MusicTrack9Signature>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "__dt__Q26engine26Vector<Q26engine8TapeBeat>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "__dt__Q26engine12AtomicNumberFv" = "__dt__Q26engine11SoundSourceFv";
    "__dt__Q26engine14GeneratedVoiceFv" = "__dt__Q26engine11StreamVoiceFv";
    "Grow__Q26engine35VectorBase<PQ26engine11SoundPlayer>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Serialize__Q26engine16EventUnk4ED0D69FFRQ26engine10SerializerUl" = "Serialize__Q26engine26Camera3DComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine16EventAnimChangedFRQ26engine10SerializerUl" = "Serialize__Q26engine26Camera3DComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine18EventSetFloatInputFRQ26engine10SerializerUl" = "Serialize__Q26engine29FixedCameraComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine16EventGroupActionFRQ26engine10SerializerUl" = "Serialize__Q26engine29FixedCameraComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine14EventPlayMusicFRQ26engine10SerializerUl" = "Serialize__Q26engine32AFXPostProcessComponent_TemplateFRQ26engine10SerializerUl";
    "Grow__Q26engine37VectorBase<PQ26engine13SoundModifier>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine45VectorBase<Q26engine22SoundCategory_Template>FUlUll" = "Grow__Q26engine33VectorBase<Q26engine10ActorInput>FUlUll";
    "Grow__Q26engine52VectorBase<Q36engine20SoundConfig_Template8MusicSet>FUlUll" = "Grow__Q26engine46VectorBase<Q36engine10ActorInput11Description>FUlUll";
    "Grow__Q26engine50VectorBase<Q36engine20SoundConfig_Template6Player>FUlUll" = "Grow__Q26engine46VectorBase<Q36engine10ActorInput11Description>FUlUll";
    "__ct__Q26engine26Vector<Q26engine8StringId>FRCQ26engine26Vector<Q26engine8StringId>" = "__ct__Q26engine65Vector<PQ26engine45BlendTreeNode<Q26engine19AnimationTreeResult>>FRCQ26engine65Vector<PQ26engine45BlendTreeNode<Q26engine19AnimationTreeResult>>";
    "__ct__Q26engine33Vector<PQ26engine13SoundModifier>FRCQ26engine33Vector<PQ26engine13SoundModifier>" = "__ct__Q26engine65Vector<PQ26engine45BlendTreeNode<Q26engine19AnimationTreeResult>>FRCQ26engine65Vector<PQ26engine45BlendTreeNode<Q26engine19AnimationTreeResult>>";
    "__ct__Q26engine6VolumeFRCQ26engine6Volume" = "__ct__Q26engine5AngleFRCQ26engine5Angle";
    "SerializeMembers__Q36engine20SoundConfig_Template8MusicSetFRQ26engine10SerializerUl" = "SerializeMembers__Q36engine26FeedbackFXManager_Template5AliasFRQ26engine10SerializerUl";
    "Destroy<Q26engine11EventBusMix>__6engineFPQ26engine11EventBusMix_v" = "Destroy<Q26engine59BlendTreeTransitionTemplate<Q26engine19AnimationTreeResult>>__6engineFPQ26engine59BlendTreeTransitionTemplate<Q26engine19AnimationTreeResult>_v";
    "__ct__Q26engine40VectorData<Q26engine17SoundBus_Template>Fv" = "__ct__Q26engine16TextureReferenceFv";
    "SetLabel__Q26engine10TapePlayerFRCQ26engine8StringId" = "SetResource__Q26engine13SoundInstanceFRCQ26engine16TextureReference";
    "SetCapacity__Q26engine42SmallVector<PQ26engine13SoundModifier,1,5>FUl" = "SetCapacity__Q26engine32SmallVector<PQ26engine4View,1,5>FUl";
    "SetReflectionsDelay__Q26engine14ReverbSettingsFUl" = "NANDSetUserData";
    "SetRoomSize__Q26engine14ReverbSettingsFf" = "SetCursorX__Q36nw4hbm2ut10CharWriterFf";
    "SetRoomReverb__Q26engine14ReverbSettingsFf" = "SetInitialAngle__Q26engine8PickableFf";
    "SetRoomDensity__Q26engine14ReverbSettingsFf" = "SetPosition__Q26engine18TapeCase_ComponentFf";
    "SetPreDelay__Q26engine14ReverbSettingsFf" = "SetUnkE0__Q26engine6CameraFf";
    "__pl__Q36engine36VectorBase<Q26engine13TapeCaseEntry>8IteratorCFl" = "__pl__Q36engine28VectorBase<Q26engine6BusMix>8IteratorCFl";
    "__ct__Q26engine10FadeCurvesFv" = "__ct__Q26engine32Map<Ul,Q36engine4Path9Directory>Fv";
    "Create__Q26engine8ZRollOffCFv" = "CreateObject<Q26engine8ZRollOff>__6engineFv_Pv";
    "__dt__Q26engine41Vector<Q26engine22SoundCategory_Template>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "__dt__Q26engine37Vector<Q26engine18FadeCurve_Template>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "__dt__Q26engine48Vector<Q36engine20SoundConfig_Template8MusicSet>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "__dt__Q26engine46Vector<Q36engine20SoundConfig_Template6Player>Fv" = "__dt__Q26engine33Vector<PQ26engine13ObjectFactory>Fv";
    "__ct__Q26engine38Map<Ul,PCQ26engine17SoundBus_Template>Fv" = "__ct__Q26engine32Map<Ul,Q36engine4Path9Directory>Fv";
    "__dt__Q26engine15BusPitchCommandFv" = "__dt__Q26engine21BezierCurveFloatMultiFv";
    "__dt__Q26engine16BusFilterCommandFv" = "__dt__Q26engine21BezierCurveFloatMultiFv";
    "__dt__Q26engine16BusVolumeCommandFv" = "__dt__Q26engine21BezierCurveFloatMultiFv";
    "Serialize__Q26engine16BusVolumeCommandFRQ26engine10SerializerUl" = "Serialize__Q26engine29FixedCameraComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine16BusFilterCommandFRQ26engine10SerializerUl" = "Serialize__Q26engine29FixedCameraComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine15BusPitchCommandFRQ26engine10SerializerUl" = "Serialize__Q26engine26Camera3DComponent_TemplateFRQ26engine10SerializerUl";
    "Serialize__Q26engine13BusMixCommandFRQ26engine10SerializerUl" = "Serialize__Q26engine17EventVideoCaptureFRQ26engine10SerializerUl";
    "Grow__Q26engine37VectorBase<PQ26engine13EventListener>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine46VectorBase<Q36engine17AutoEventListener5Entry>FUlUll" = "Grow__Q26engine46VectorBase<Q36engine10ActorInput11Description>FUlUll";
    "Grow__Q26engine37VectorBase<PQ26engine13MusicInstance>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Create__Q26engine5SceneCFv" = "CreateObject<Q26engine5Scene>__6engineFv_Pv";
    "CreateObject<Q26engine5Actor>__6engineFv_Pv" = "Create__Q26engine5ActorCFv";
    "__nw__Q26engine5ActorFUlPv" = "__cl__Q36engine32Map<Ul,Q36engine4Path9Directory>6GetKeyCFRCQ26engine33Pair<Ul,Q36engine4Path9Directory>";
    "SerializeMembers__Q26engine14SharedTemplateFRQ26engine10SerializerUl" = "SerializeMembers__Q26engine17PhysShapePolylineFRQ26engine10SerializerUl";
    "Grow__Q26engine35VectorBase<PQ26engine11PackRequest>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine38VectorBase<PQ26engine14ResourceLoader>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "__ct__Q26engine27Map<Ul,PQ26engine8Resource>Fv" = "__ct__Q26engine32Map<Ul,Q36engine4Path9Directory>Fv";
    "Grow__Q26engine46VectorBase<PQ26engine22PleoDashRepresentation>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine45VectorBase<PQ26engine21PleoDashAdaptationSet>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "IsStatic__Q26engine11PleoDashMpdFv" = "GXGetTexObjUserData";
    "clear__Q26engine43VectorBase<Q36engine11Animation3D8NodeName>Fv" = "clear__Q26engine32VectorBase<Q36engine5Curve4Node>Fv";
    "__ct__Q36engine43VectorBase<Q36engine11Animation3D8NodeName>8IteratorFRCQ36engine43VectorBase<Q36engine11Animation3D8NodeName>8Iterator" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__ne__Q36engine43VectorBase<Q36engine11Animation3D8NodeName>8IteratorCFRCQ36engine43VectorBase<Q36engine11Animation3D8NodeName>8Iterator" = "__ne__Q36engine42Map<Q26engine8StringId,Q26engine8Feedback>8IteratorCFRCQ36engine42Map<Q26engine8StringId,Q26engine8Feedback>8Iterator";
    "__ct__Q36engine40VectorBase<Q36engine11Animation3D5Track>8IteratorFRCQ36engine40VectorBase<Q36engine11Animation3D5Track>8Iterator" = "__ct__Q23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>FRCQ23std219__wrap_iterator<Q23std140vector<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,Q212videodecoder63Allocator<PQ212videodecoder31Decoder_WebM_StreamAdaptiveFile,5>>,PCPQ212videodecoder31Decoder_WebM_StreamAdaptiveFile>";
    "__ne__Q36engine40VectorBase<Q36engine11Animation3D5Track>8IteratorCFRCQ36engine40VectorBase<Q36engine11Animation3D5Track>8Iterator" = "__ne__Q36engine42Map<Q26engine8StringId,Q26engine8Feedback>8IteratorCFRCQ36engine42Map<Q26engine8StringId,Q26engine8Feedback>8Iterator";
    "__vc__Q26engine38VectorBase<Q36engine11Animation3D3Key>FUl" = "__vc__Q26engine74VectorBase<Q26engine51BlendTreeTransition<Q26engine19AnimationTreeResult>>FUl";
    "Grow__Q26engine43VectorBase<Q36engine11Animation3D8NodeName>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine46VectorBase<Q36engine11Animation3D10TrackState>FUlUll" = "Grow__Q26engine52VectorBase<Q36engine23AnimMeshVertexComponent5Batch>FUlUll";
    "clear__Q26engine48VectorBase<Q36engine11EventSender12ListenerList>Fv" = "clear__Q26engine39VectorBase<Q36engine10Skeleton3D5Group>Fv";
    "__dt__Q26engine48VectorBase<Q36engine11EventSender12ListenerList>Fv" = "__dt__Q26engine39VectorBase<Q36engine10Skeleton3D5Group>Fv";
    "Grow__Q26engine48VectorBase<Q36engine11EventSender12ListenerList>FUlUll" = "Grow__Q26engine39VectorBase<Q36engine10Skeleton3D5Group>FUlUll";
    "__vc__Q26engine34VectorBase<Q26engine11EventBusMix>FUl" = "__vc__Q26engine45VectorBase<Q26engine22Animation3DDescription>FUl";
    "Grow__Q26engine40VectorBase<PQ26engine16Animation3DTrack>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "Grow__Q26engine39VectorBase<Q26engine16TextureReference>FUlUll" = "Grow__Q26engine35VectorBase<PQ26engine11PendingRead>FUlUll";
    "swap__Q26engine46VectorBase<Q36engine11Animation3D10TrackState>FRQ26engine46VectorBase<Q36engine11Animation3D10TrackState>" = "swap__Q26engine70VectorBase<PCQ26engine45BlendTreeNode<Q26engine19AnimationTreeResult>>FRQ26engine70VectorBase<PCQ26engine45BlendTreeNode<Q26engine19AnimationTreeResult>>";
    __ArenaLo = (_db_stack_addr + 0xf) & ~0xf;
    __ArenaHi = $ARENAHI;
}

FORCEACTIVE
{
    $FORCEACTIVE
}
