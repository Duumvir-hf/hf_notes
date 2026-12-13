typedef unsigned char   undefined;

typedef unsigned char    bool;
typedef unsigned char    byte;
typedef unsigned int    dword;
typedef unsigned long long    GUID;
typedef pointer32 ImageBaseOffset32;

typedef long long    longlong;
typedef unsigned long long    qword;
typedef unsigned char    uchar;
typedef unsigned int    uint;
typedef unsigned long    ulong;
typedef unsigned long long    ulonglong;
typedef unsigned char    undefined1;
typedef unsigned short    undefined2;
typedef unsigned int    undefined3;
typedef unsigned int    undefined4;
typedef unsigned long long    undefined8;
typedef unsigned short    ushort;
typedef short    wchar_t;
typedef unsigned short    word;
typedef struct AircraftLogic AircraftLogic, *PAircraftLogic;

typedef struct ISerializable ISerializable, *PISerializable;

typedef struct ISerializableVFTABLE ISerializableVFTABLE, *PISerializableVFTABLE;

typedef struct EscadraName EscadraName, *PEscadraName;

typedef enum EObjectCode { /* Per-class tag stored in IObject/ISerializable code at +0x28 (serialized as m_code) and used by DynNewSerializable 0x1402024e0 to pick a constructor on load. Values are class constants, not flags: each concrete class hard-codes its own. Every CODE_ value that DynNewSerializable dispatches is annotated with the constructor it reaches and the allocation size it returns; values that no dispatch path reaches are marked as such. Two dispatched values (0x40000, 0x100003) were missing and are added here. */
    CODE_IOBJECT=1,
    CODE_ISERIALIZABLE=3,
    CODE_NODE=7,
    CODE_BODY=15,
    CODE_FRAME=31,
    CODE_CREATURE=47,
    CODE_MARK=71,
    CODE_LOCATION=199,
    CODE_ESCADRA=327,
    CODE_INTEL=515,
    CODE_UNIT=1095,
    CODE_SHIPPART=2051,
    CODE_LAUNCHED=4167,
    CODE_EXPLOSION=8263,
    CODE_RADIOBEACON=262144,
    CODE_GUI=262159,
    CODE_PANEL=786447,
    CODE_LASTPLAYERPOSDATA=1048579,
    CODE_SLIDER=1310735,
    CODE_LIST=2359311,
    CODE_OBJECTLIST=4456463,
    CODE_LABLE=8650767,
    CODE_REPLICA=17039375,
    CODE_UNDEF_24=33554435,
    CODE_CHARACTER2D=67108867,
    CODE_ANISTATE=134217731,
    CODE_ANIROUT=268435459,
    CODE_SPRITE=536870915,
    CODE_MESH=1073741827,
    CODE_SLOT=2147483651,
    CODE_SLINK=4294967299,
    CODE_JOINT=8589934595,
    CODE_SCRIPT=17179869187,
    CODE_DIALOG=34359738371,
    CODE_NPC=68719476739,
    CODE_KEYBIND=137438953475,
    CODE_UNDEF_37=274877906947,
    CODE_FXPS=549755813891,
    CODE_MAPSHIP=1099511627779,
    CODE_ITEM=2199023255555,
    CODE_MAPDECAL=4398046511107,
    CODE_AADEFENCE=8796093022215,
    CODE_HISTORYDESIGN=17592186044419,
    CODE_MISSILE=70368744181831,
    CODE_AIRCRAFT_LOGIC=140737488355331,
    CODE_CRAFT=140737488359495,
    CODE_GUI_BINDING=562949953683471
} EObjectCode;

typedef struct DLL<Property> DLL<Property>, *PDLL<Property>;

typedef union Char16CharP Char16CharP, *PChar16CharP;

typedef struct Property Property, *PProperty;

typedef struct PropertyVFTABLE PropertyVFTABLE, *PPropertyVFTABLE;

union Char16CharP {
    char array[16];
    char *ptr;
};

struct EscadraName { /* MSVC std::string (SSO): 16B inline-buf/heap-ptr union, length, capacity. Not Escadra-specific; same layout in every game version. */
    union Char16CharP buffer; /* SSO storage, 16 bytes, modelled as the union /auto_structs/Char16CharP (char[16] 'array' | char* 'ptr'). Inline characters while maxLength <= 15, heap pointer once the text outgrows the buffer; every accessor branches on maxLength > 15 to pick. Renamed from 'string': it is storage, not a std::string. logdot/highfleet-rs escadra_string.rs union CharPointer @0. */
    ulonglong length; /* strlen of the stored text, terminator excluded (escadra_string.rs length @0x10). Writers keep it in sync with the buffer, e.g. the inline Link/Property initialisers store 0 at +0x48 with the buffer at +0x38 and 0xf at +0x50. */
    ulonglong maxLength; /* Greatest number of characters the storage can hold: 15 for the inline buffer (16 bytes minus the terminator), otherwise (malloc size - 1). Constructors store 0xf (Property::Property 0x14018f6f0; 0x140185530 writes 0xf at +0x50). Kept over 'capacity' because the value is a character count one below the byte capacity - escadra_string.rs max_length @0x18. */
};

struct ISerializable { /* IObject + property list + serialization gate, 0x48 bytes (not 0x41). The 1.163 allocation evidence fixes the extent: ObjectsLibrary (0x140281500) is a class with no members of its own and its constructor sites allocate New(0x48); Item (0x140289020) places its two int members at 0x48/0x4c in a New(0x50) allocation. So the prefix really spans 0x41..0x48, matching logdot/highfleet-rs general/i_serializable.rs (unknown_0041h: [u8; 7]). Today those 7 bytes live outside this structure as filler in Node/Body/Profile/Item/ObjectsLibrary. */
    struct ISerializableVFTABLE *vfTable; /* Primary vtable: IObjectVFTable 0x140368958 for the base, ISerializableVFTable 0x140368998 for this class, 8 slots. Every derived constructor overwrites it with its own table. */
    struct EscadraName classname; /* serialized as m_classname; each constructor CopyString's its class name here (e.g. "Item" 0x140289020, "ObjectsLibrary" 0x140281500). */
    enum EObjectCode code; /* serialized as m_code; the class tag that DynNewSerializable 0x1402024e0 dispatches on (e.g. this->code = CODE_ITEM in 0x140289020). */
    struct DLL<Property> *properties; /* Property list registered by ISerializable::AddProperty 0x1401924e0. */
    longlong propertyCount; /* Element count of the properties list. */
    bool serializationGate; /* Gate on property registration and serialization. ISerializable::Serialize 0x140190820 returns immediately when 0 and AddProperty 0x1401924e0 registers nothing; GUI's initializeGuiProperties 0x14015FA60 tests 'CMP byte [RDI+0x40],BL' before all 56 of its registrations, so the gate applies to every class, not just Node. */
    undefined field6_0x41[7]; /* Tail of the ISerializable prefix (repo: unknown_0041h). Never written by any constructor observed; the next class-owned member always starts at 0x48 because the 4-byte-aligned members that follow need offset 0x48. */
};

struct AircraftLogic {
    struct ISerializable base; /* Inherited ISerializable prefix, nested per plan rule 2. AircraftLogic's own members start at 0x48. */
    undefined **field1_0x48;
    undefined8 field2_0x50;
    undefined8 field3_0x58;
    undefined field4_0x60[1];
    undefined field5_0x61[1];
    undefined field6_0x62[1];
    undefined field7_0x63[1];
    undefined8 field8_0x64;
    undefined8 field9_0x6c;
    undefined field10_0x74[1];
    undefined field11_0x75[1];
    undefined field12_0x76[1];
    undefined field13_0x77[1];
    undefined8 field14_0x78;
    undefined8 field15_0x80;
    undefined field16_0x88[1];
    undefined field17_0x89[1];
    undefined field18_0x8a[1];
    undefined field19_0x8b[1];
    undefined field20_0x8c[1];
    undefined field21_0x8d[1];
    undefined field22_0x8e[1];
    undefined field23_0x8f[1];
    undefined field24_0x90[1];
    undefined field25_0x91[1];
    undefined field26_0x92[1];
    undefined field27_0x93[1];
    undefined4 field28_0x94;
    undefined4 field29_0x98;
    undefined gunType?[1]; /* Created by retype action */
    undefined field31_0x9d[1];
    undefined field32_0x9e[1];
    undefined field33_0x9f[1];
    float gunReloadTime; /* Float property 'gunReloadTime' (FProperty) registered at 0x14000e090, which copies the 4-byte value read from this+0xa0. */
    undefined field35_0xa4[1];
    undefined field36_0xa5[1];
    undefined field37_0xa6[1];
    undefined field38_0xa7[1];
    float gunRateTime; /* Float property 'gunRateTime' (FProperty) registered at 0x14000e090 from this+0xa8; the serializer reads only 4 bytes, so the following 4 bytes (0xac) are a separate member. */
    int gunLoad; /* Int property 'gunLoad' (IProperty) registered at 0x14000e090 from this+0xac (4-byte read, tag 0 = int). */
    int gunMaxLoad; /* Int property 'gunMaxLoad' (IProperty) registered at 0x14000e090 from this+0xb0. */
    int gunAmmunition; /* Int property 'gunAmmunition' (IProperty) registered at 0x14000e090 from this+0xb4. */
    undefined4 field43_0xb8;
    undefined field44_0xbc[1];
    undefined field45_0xbd[1];
    undefined field46_0xbe[1];
    undefined field47_0xbf[1];
    longlong field48_0xc0;
    undefined field49_0xc8[1];
    undefined field50_0xc9[1];
    undefined field51_0xca[1];
    undefined field52_0xcb[1];
    undefined8 field53_0xcc;
    undefined field54_0xd4[1];
    undefined field55_0xd5[1];
    undefined field56_0xd6[1];
    undefined field57_0xd7[1];
    undefined8 field58_0xd8;
    undefined8 field59_0xe0;
    undefined8 field60_0xe8;
    undefined8 field61_0xf0;
    undefined field62_0xf8[1];
    undefined field63_0xf9[1];
    undefined field64_0xfa[1];
    undefined field65_0xfb[1];
    undefined field66_0xfc[1];
    undefined field67_0xfd[1];
    undefined field68_0xfe[1];
    undefined field69_0xff[1];
    undefined **field70_0x100;
    undefined8 field71_0x108;
    undefined8 field72_0x110;
    undefined4 field73_0x118;
    undefined field74_0x11c[1];
    undefined field75_0x11d[1];
    undefined field76_0x11e[1];
    undefined field77_0x11f[1];
    longlong listBombs; /* Registered by the class property registrar at 0x14000e090, which stores only a pointer to this field (list kind tag 7, list property vtable 0x140352568) and no value copy. Container/element type still unresolved. */
    undefined8 field79_0x128;
    longlong listNurses; /* Registered by the class property registrar at 0x14000e090, which stores only a pointer to this field (list kind tag 7, list property vtable 0x140352568) and no value copy. Container/element type still unresolved. 'Nurse' is the NURS rocket series. */
    undefined8 field81_0x138;
    longlong listAAMissiles; /* Registered by the class property registrar at 0x14000e090, which stores only a pointer to this field (list kind tag 7, list property vtable 0x140352568) and no value copy. Container/element type still unresolved. */
    undefined8 field83_0x148;
    undefined **field84_0x150;
    undefined8 field85_0x158;
    undefined8 field86_0x160;
    undefined8 field87_0x168;
    undefined8 field88_0x170;
    undefined **field89_0x178;
    undefined8 field90_0x180;
    undefined8 field91_0x188;
    undefined field92_0x190[1];
    undefined field93_0x191[1];
    undefined field94_0x192[1];
    undefined field95_0x193[1];
    undefined8 field96_0x194;
    undefined8 field97_0x19c;
    int gunItemTypeIndex; /* Int property 'gunItemTypeIndex' (IProperty) registered at 0x14000e090 from this+0x1a4 - the gun's ammo-list index. Renamed from the earlier unsupported guess 'ammo_index'. */
    undefined field99_0x1a8[1];
    undefined field100_0x1a9[1];
    undefined field101_0x1aa[1];
    undefined field102_0x1ab[1];
    undefined field103_0x1ac[1];
    undefined field104_0x1ad[1];
    undefined field105_0x1ae[1];
    undefined field106_0x1af[1];
};

struct DLL<Property> {
    struct DLL<Property> *next;
    struct DLL<Property> *prev;
    struct Property *data;
};

struct PropertyVFTABLE {
    pointer field0_0x0;
    undefined *serialize; /* Virtual slot 1 (WriteField): writes the property's text line(s) to an output stream. Reached from ISerializable::Serialize 0x140190820, which calls [prop->vfTable+8](prop, stream) for every property in the object's DLL. Implementations: Serialize_WriteInt32Field 0x140190bb0 (iProperty slot 1), sProperty_SerializeString 0x140191130, VProperty::Serialize_ 0x1401912a0. Slot still typed as a raw pointer; a real function signature needs FunctionDefinition support. */
    undefined *readField; /* Virtual slot 2: parses the property's textual value into its bound storage. Reached from ISerializable::Deserialize 0x14018fa40, which calls [prop->vfTable+0x10](prop, name, value, owner) when the parsed member name matches this property's name. Implementations: iProperty_ReadField 0x14018ffb0 (atoi through the int* at this+0x30), sProperty_ReadField 0x1401905a0, VProperty::DeserializeDynamic 0x140190660. Was unnamed in saved layout. */
    undefined *clear; /* Virtual slot 3: discards the property's current contents at the start of a deserialize pass. Reached from ISerializable::Deserialize 0x14018fa40, which calls [prop->vfTable+0x18](prop) once for every property before any value is parsed. VProperty::Clear 0x140191e90 deletes the stored children and empties the vector; viProperty uses ListProperty_ResetValues 0x140191ef0; the scalar classes point this slot at _guard_check_icall 0x140005e70, an empty body. Replaces the unverified name Deserialize?. */
};

struct Property { /* 14033c4a0 */
    struct PropertyVFTABLE *vfTable;
    struct EscadraName propertyName;
};

struct ISerializableVFTABLE { /* 14033c4c8 */
    pointer destructor?;
    pointer field1_0x8;
    pointer Serialize;
    pointer Desearialzie;
    pointer SerializeHeader;
    pointer Deserealize;
    pointer AlwaysReturnOne;
    pointer SomethingWithProperties;
};

typedef struct Body Body, *PBody;

typedef struct Node Node, *PNode;

typedef struct b2Fixture b2Fixture, *Pb2Fixture;

typedef struct b2Body b2Body, *Pb2Body;

typedef struct Vec2 Vec2, *PVec2;

typedef struct DLL<Joint> DLL<Joint>, *PDLL<Joint>;

typedef struct CVec<ISerializable> CVec<ISerializable>, *PCVec<ISerializable>;

typedef struct CVec<int> CVec<int>, *PCVec<int>;

typedef struct Link Link, *PLink;

typedef struct CVec<float> CVec<float>, *PCVec<float>;

typedef struct Sprite Sprite, *PSprite;

typedef struct DLL<Link> DLL<Link>, *PDLL<Link>;

typedef struct DLL<Node> DLL<Node>, *PDLL<Node>;

typedef struct b2Shape b2Shape, *Pb2Shape;

typedef struct b2FixtureProxy b2FixtureProxy, *Pb2FixtureProxy;

typedef struct b2Filter b2Filter, *Pb2Filter;

typedef struct b2World b2World, *Pb2World;

typedef struct Joint Joint, *PJoint;

typedef struct LinkVFTABLE LinkVFTABLE, *PLinkVFTABLE;

typedef enum b2ShapeType { /* b2Shape::Type, stored as an int32 at b2Shape+0x08. It selects the per-class size in b2Fixture_Destroy 0x140320cb0 (0x18 / 0x38 / 0xa0 / 0x30) and indexes the 4x4 contact factory table in b2Contact_Create 0x140325a70 by (typeB*4 + typeA). Values are class tags, not flags. The concrete classes are pinned by those two dispatches plus the explicit stores in b2PolygonShape_Clone (2) and b2EdgeShape_Clone (1); circle (0) and chain (3) are placed by the contact table's first column/row (index 0 = circle+circle, 3/12 = chain+circle) and by their free sizes. */
    e_circle=0,
    e_edge=1,
    e_polygon=2,
    e_chain=3
} b2ShapeType;

typedef struct b2AABB b2AABB, *Pb2AABB;

typedef struct b2BlockAllocator b2BlockAllocator, *Pb2BlockAllocator;

typedef struct b2StackAllocator b2StackAllocator, *Pb2StackAllocator;

typedef struct b2ContactManager b2ContactManager, *Pb2ContactManager;

struct Vec2 { /* Two 32-bit floats, 8 bytes. NOT 16: every accessor and copy is 8 bytes wide - Vec2_IsZero 0x1400188c0, Vec2_Add 0x140018a90, Vec2_Subtract 0x140018b40, Vec2_Scale 0x1400188f0, Vec2_DistanceSq 0x140028010, Vec2_DivScalar 0x14012ca00; Body_CopyWorldPositionTo 0x140048050 and Node_GetWorldPosition 0x140048b60 store/clear a single qword. */
    float x; /* serialized as m_position.x (key string 0x140352d40) and m_scale.x (0x140352ea8); Vec2_Add 0x140018a90 reads/writes float [0]. */
    float y; /* serialized as m_position.y (0x140352d50) and m_scale.y (0x140352eb8); read as float [1] by Vec2_IsZero 0x1400188c0 and Vec2_Add 0x140018a90. */
};

struct b2AABB { /* b2AABB: four consecutive floats, lower bound then upper bound. Exactly 16 bytes, established two ways: b2PolygonShape_ComputeAABB 0x140318b20 writes min x/y at +0/+4 and max x/y at +8/+0xc, and b2Fixture_Synchronize 0x140320ea0 merges two such outputs into a b2FixtureProxy whose own fixture pointer starts at +0x10. No allocation site exists because it is only ever embedded. */
    struct Vec2 lowerBound; /* Minimum x/y. b2PolygonShape_ComputeAABB 0x140318b20 writes (vertex_min - radius) to +0/+4; b2Fixture_Synchronize 0x140320ea0 component-wise MINS two computed boxes and stores the result at proxy+0/+4. */
    struct Vec2 upperBound; /* Maximum x/y. Same writers as lowerBound at +8/+0xc (ComputeAABB adds the polygon radius, Synchronize takes the component-wise MAX). */
};

struct b2FixtureProxy { /* One broad-phase proxy per shape child. Length 0x20 is exact: b2Fixture_Create allocates childCount << 5 bytes and all three users (CreateProxies, DestroyProxies, Synchronize) advance the array by 0x20. Order is proven by the writers: the AABB is filled first by the shape's ComputeAABB virtual, the owning fixture pointer is stored at +0x10, then the child index at +0x18 and the broad-phase id at +0x1c. */
    struct b2AABB aabb; /* Fat AABB of this child. b2Fixture_CreateProxies and b2Fixture_Synchronize pass the record address itself as the shape's ComputeAABB output, and the merged floats land at +0/+4/+8/+0xc; the same address is then handed to b2BroadPhase_CreateProxy/MoveProxy. */
    struct b2Fixture *fixture; /* Back-pointer to the owning fixture. Stored by b2Fixture_CreateProxies (*(lVar3+0x10) = fixture) and zeroed for every record by b2Fixture_Create's initialisation loop. CreateProxies then hands the record address to b2BroadPhase_CreateProxy as its userData, so the broad phase reaches the fixture through this field when it builds contact pairs; the pair-update code itself was not decompiled here. */
    int childIndex; /* Index of the shape child this proxy covers. b2Fixture_CreateProxies stores its loop counter at +0x18; b2Fixture_Synchronize passes the same slot (pfVar1[6]) as ComputeAABB's childIndex argument. */
    int proxyId; /* Broad-phase node id. b2Fixture_Create initialises every record to 0xffffffff; b2Fixture_CreateProxies stores b2BroadPhase_CreateProxy's id; DestroyProxies reads it and resets it to 0xffffffff; Synchronize and Refilter pass it to MoveProxy/BufferMove. */
};

struct Sprite { /* Highfleet 1.163 Sprite (ISerializable-derived, NOT a Node/Body). 424 bytes (0x1A8): DynNewSerializable 0x1402024e0 dispatches class code 0x20000003 (CODE_SPRITE) to New(0x1a8)+CreateSprite 0x1402ddbd0, and Sprite_CreateChild 0x1402ec7a0 allocates New(0x1a8). Layout from Sprite_ConstructorDefault 0x1402ddcb0, createSprite_ 0x1402dfc60, Sprite_SerializeToStream 0x1402e1420, the key dispatcher 0x1402df020, Sprite_CopyFrom 0x1402de080 and the destructor 0x1402ddec0. WARNING: the separate plain (non-serializable) HGE sprite class is also 0x1a8 bytes (URSprite_EnsureCreated 0x140179220) - hgeSprite_SetTextureRect 0x140171d50 / hgeSprite_SetFrame 0x14016cfa0 access offsets such as 0x20/0x74/0xCC/0x160 that belong to THAT class and must not be used to name this one. */
    struct ISerializable base; /* Inherited prefix. Parent is ISerializable (72 = 0x48), NOT Node/Body: Sprite_ConstructorDefault 0x1402ddcb0, Sprite_CopyConstructor 0x1402ddad0 and CreateSprite 0x1402ddbd0 all call ISerializable::ISerializable and then install SpriteVFTABLE 0x1403762d8, whose 8 slots match every ISerializable vtable (dtor 0x1402de2c0, shared generic serialize/deserialize, slot 4 = Sprite_SerializeToStream 0x1402e1420, slot 5 = the Sprite key dispatcher 0x1402df020). Sprite's own members therefore begin at 0x48. */
    undefined field1_0x48[8]; /* 8 bytes directly after the ISerializable prefix. createSprite_ 0x1402dfc60 stores one dword of 0 at 0x48 and nothing else touches the region: it is not serialized (no key in Sprite_SerializeToStream 0x1402e1420 or the key dispatcher 0x1402df020) and Sprite_CopyFrom 0x1402de080 does not copy it. */
    longlong type; /* serialized as m_type: Sprite_SerializeToStream 0x1402e1420 prints the qword at this+0x50 as an unsigned integer when non-zero, and 0x1402df020 parses it with _atoi64; default 0 (createSprite_ 0x1402dfc60). Width is 8, not int. */
    struct Vec2 position; /* serialized as m_position.x / m_position.y (two floats, one 8-byte store in createSprite_ 0x1402dfc60 and in Sprite_CopyFrom 0x1402de080; Sprite_CreateChild 0x1402ec7a0 writes the pair). */
    float angle; /* serialized as m_angle; Sprite_SerializeToStream 0x1402e1420 reads float [this+0x60], default 0 (createSprite_ 0x1402dfc60). */
    float z; /* serialized as m_z; default 1.0 stored by createSprite_ 0x1402dfc60 (MOV dword [RBX+0x64],0x3f800000). */
    struct Vec2 scale; /* serialized as m_scale.x / m_scale.y; both default 1.0 (createSprite_ 0x1402dfc60); Sprite_CreateChild 0x1402ec7a0 overwrites the pair. */
    byte tile; /* serialized as m_tile (emitted as 'true' when non-zero). Raw flag byte; createSprite_ 0x1402dfc60 clears a word at 0x70, covering tile and adjust. */
    byte adjust; /* serialized as m_adjust (emitted as 'true' when non-zero). Raw flag byte; cleared by the same word store at 0x70. */
    undefined field9_0x72[6]; /* 6 bytes between m_adjust and the animation pointer. Never serialized, never copied by Sprite_CopyFrom 0x1402de080, never zeroed by createSprite_ 0x1402dfc60. */
    undefined8 animation; /* Pointer to the HGE animation object: Sprite_CreateAnimation 0x1402def10 allocates New(0x1c8) and stores it here, SpriteLoad_ 0x1402dfef0 and Sprite_LoadAnimationAndMedia 0x1402dfe10 overwrite it with the media resolved from m_animation_name, and the destructor 0x1402ddec0 frees it (plus its texture at +0x160). Not serialized; no hgeAnimation datatype exists in the program, so the field stays undefined8. */
    undefined8 secondaryMedia; /* Pointer to the second resolved media object: Sprite_LoadAnimationAndMedia 0x1402dfe10 stores the result of the media lookup for its third argument, SpriteLoad_ 0x1402dfef0 looks up m_animation_name + "_mip" and stores it here, and Sprite_UpdateAnimation 0x1402e2200 forwards direction changes to it. Not serialized, not copied. */
    undefined field12_0x88[8]; /* 8 bytes between the second media pointer and m_animation_name. Nothing in the constructor 0x1402ddcb0, createSprite_ 0x1402dfc60, the serializer 0x1402e1420, the key dispatcher 0x1402df020, Sprite_CopyFrom 0x1402de080 or the destructor 0x1402ddec0 touches it. */
    struct EscadraName animationName; /* serialized as m_animation_name (EscadraName: inline buffer 0x90, length 0xa0, capacity 0xa8 - the std::string at this+0x90 in Sprite_CopyFrom/CopyString/CopyEscadraName). Sprite_SelectAnimation 0x1402debd0 overwrites it from the picked Anistate record, SpriteLoad_ logs it in the 'ERR: Sprite::load can't get m_animation' message, the destructor 0x1402ddec0 frees it. */
    struct EscadraName animationFileName; /* serialized as m_animation_file_name (length 0xc0, capacity 0xc8). Filled by the key dispatcher 0x1402df020 via stringCopyWithMemoryFree(this+0xb0); the destructor 0x1402ddec0 uses its length (together with the byte at 0xd0) as the guard for releasing the animation. */
    byte animationCreated; /* hypothesis: marks an animation built at runtime rather than loaded by name. Sprite_CreateAnimation 0x1402def10 stores 1 here; the destructor 0x1402ddec0 releases the animation object only when m_animation_file_name is non-empty or this byte is set. Not serialized, not copied. */
    undefined field16_0xd1[3]; /* 3 bytes of padding before m_blend_mode; only the byte at 0xd0 is used. */
    int blendMode; /* serialized as m_blend_mode; default 2 (createSprite_ 0x1402dfc60); copied by Sprite_CopyFrom 0x1402de080; Ground draw path writes it on child sprites. */
    int animationMode; /* serialized as m_animation_mode; default -1. Holds the animation flags: Sprite_SelectAnimation 0x1402debd0 copies the selected record's dword at +0x90 here and Sprite_LoadAnimationAndMedia 0x1402dfe10 seeds it from the animation's +0x1b8 when it is -1. */
    float animationSpeed; /* serialized as m_animation_speed; default -1.0 (createSprite_ 0x1402dfc60). Recomputed every frame from speedMin/speedMax/speedCurve by Sprite_UpdateAnimation 0x1402e2200; Sprite_LoadAnimationAndMedia 0x1402dfe10 replaces -1.0 with 1.0/animation+0x1b0. */
    float animationTime; /* Runtime playhead inside the current animation: Sprite_UpdateAnimation 0x1402e2200 advances it by speed*frame_time and wraps/clamps it against the animation's frame count at +0x1c0; Sprite_SelectAnimation 0x1402debd0 resets it to 0 (or to frames-1). Not serialized, not copied by Sprite_CopyFrom 0x1402de080. */
    undefined field21_0xe4[4]; /* 4 bytes zeroed together with animationTime by the single qword store at 0xe0 (createSprite_ 0x1402dfc60, Sprite_LoadAnimationAndMedia 0x1402dfe10). No reader found; the qword store is the only evidence of its extent. */
    byte fixedAnimationSpeed; /* hypothesis: disables the eased speed recomputation. Sprite_UpdateAnimation 0x1402e2200 returns early when this byte is set and animationSpeed is 0, and only zeroes it by default (createSprite_ 0x1402dfc60). Not serialized, not copied. */
    undefined field23_0xe9[3]; /* 3 bytes of padding before animationIndex; only the byte at 0xe8 is used. */
    int animationIndex; /* Index of the animation record currently selected inside the active Anistate: Sprite_SelectAnimation 0x1402debd0 reads it as the starting element and stores the picked index back. Default 0; not serialized, not copied. */
    undefined anistates[24]; /* std::vector<Anistate*> (begin 0xf0, end 0xf8, capacity 0x100; 8-byte elements). Serialized element by element as m_anistates by Sprite_SerializeToStream 0x1402e1420 and repopulated by the key dispatcher 0x1402df020; Sprite_CopyFrom 0x1402de080 deep-copies it with New(0xb0)+Anistate_CopyConstructor; the destructor destroys the elements (Array_DestroyObjectVector 0x1402dee60) and frees the storage. Left undefined[24] because the program has no CVec/std::vector datatype to point at. */
    float speedMin; /* Lower bound of the eased speed range: Sprite_UpdateAnimation 0x1402e2200 interpolates animationSpeed between this and speedMax; Sprite_LoadAnimationAndMedia 0x1402dfe10 seeds both with 1.0/animation+0x1b0 and resets the curve. Default 0. */
    float speedMax; /* Upper bound of the eased speed range, used with speedMin by Sprite_UpdateAnimation 0x1402e2200. Default 0, seeded together with speedMin. */
    float speedCurve; /* Exponent handed to powf in Sprite_UpdateAnimation 0x1402e2200 (the easing curve); default 1.0 (createSprite_ 0x1402dfc60 writes 0x3f800000). */
    int stage; /* serialized as m_stage; default 0; copied by Sprite_CopyFrom 0x1402de080 and reset by Sprite_CreateChild 0x1402ec7a0. */
    float colorR; /* serialized as m_color.r; default 1.0 (createSprite_ 0x1402dfc60); the quad helper receives &this+0x118 as the colour vector. */
    float colorG; /* serialized as m_color.g; default 1.0; copied as part of the qword at 0x118 by Sprite_CopyFrom 0x1402de080. */
    float colorB; /* serialized as m_color.b; default 1.0; copied as part of the qword at 0x120 by Sprite_CopyFrom 0x1402de080. */
    float colorA; /* serialized as m_color.a; default 1.0. */
    float opacity; /* serialized as m_opacity; default 1.0 (stored by the qword 0x3f800000 at 0x128 that also lands m_ambient = 0). */
    float ambient; /* serialized as m_ambient; default 0.0, the high dword of the qword store at 0x128. */
    int mask; /* serialized as m_mask; default 1; copied by Sprite_CopyFrom 0x1402de080. */
    byte focusable; /* serialized as m_focusable (emitted as true/false, default true). Raw flag byte: createSprite_ 0x1402dfc60 writes a 2-byte 0x101 at 0x134, so this byte and the next default to 1. */
    byte snapPixels; /* Second flag byte: set to 1 by the same word store at 0x134 (createSprite_ 0x1402dfc60) and copied by Sprite_CopyFrom 0x1402de080, but it has no serializer key, so the name and meaning are unknown. */
    undefined field39_0x136[2]; /* 2 bytes of padding before m_slot_constrain; neither the serializer 0x1402e1420, the key dispatcher 0x1402df020 nor Sprite_CopyFrom 0x1402de080 touches them. */
    int slotConstrain; /* serialized as m_slot_constrain; default -1 (createSprite_ 0x1402dfc60 stores 0xffffffff). */
    byte debris; /* serialized as m_debris (emitted as 'true' when non-zero); raw flag byte, default 0. */
    undefined field42_0x13d[3]; /* 3 bytes of padding before m_outlineBold; only the byte at 0x13c is used. */
    float outlineBold; /* serialized as m_outlineBold (a float, not a flag); default 0. Notably Sprite_CopyFrom 0x1402de080 does not copy it. */
    float paramF1; /* serialized as m_param_f1; default 0; copied by Sprite_CopyFrom 0x1402de080. */
    float paramF2; /* serialized as m_param_f2; default 0; copied by Sprite_CopyFrom 0x1402de080. */
    float paramF3; /* serialized as m_param_f3; default 0; copied by Sprite_CopyFrom 0x1402de080. */
    struct Vec2 paramV1; /* serialized as m_param_v1.x / m_param_v1.y; default 0; copied as one qword by Sprite_CopyFrom 0x1402de080. */
    struct Vec2 paramV2; /* serialized as m_param_v2.x / m_param_v2.y; default 0 (qword store in createSprite_ 0x1402dfc60); copied by Sprite_CopyFrom 0x1402de080. */
    struct Vec2 paramV3; /* serialized as m_param_v3.x / m_param_v3.y; default 0; copied by Sprite_CopyFrom 0x1402de080, the last member it copies. */
    undefined field50_0x168[4]; /* Runtime-only tail, never serialized and never copied. createSprite_ 0x1402dfc60 writes a single zero byte at 0x168, so at least one member starts here but its width and meaning are unevidenced. */
    undefined field51_0x16c[8]; /* Runtime-only tail: createSprite_ 0x1402dfc60 zeroes the qword at 0x16c; no reader found in the Sprite paths decompiled so far. */
    undefined field52_0x174[4]; /* Runtime-only tail: uninitialised by createSprite_ 0x1402dfc60 and by both constructors; extent inferred from the qword stores on either side. */
    undefined links[24]; /* std::vector with 0x58-byte elements (begin 0x178, end 0x180, capacity 0x188): the destructor 0x1402ddec0 calls the vector destructor 0x140172f10 on this+0x178, which frees the storage using a 0x58 element stride. Zero-initialised by createSprite_ 0x1402dfc60; element type and semantics unknown, and no CVec/std::vector datatype exists, so it stays undefined[24]. */
    undefined field54_0x190[8]; /* Runtime-only tail: one qword zeroed by createSprite_ 0x1402dfc60 and Sprite_ConstructorDefault 0x1402ddcb0. No serializer key, no read, and the destructor does not release anything here, so it is not an owned pointer. */
    undefined field55_0x198[8]; /* Runtime-only tail: initialised to 2 as a qword by createSprite_ 0x1402dfc60 and Sprite_ConstructorDefault 0x1402ddcb0, i.e. the low dword is 2 and the high dword 0. No read found; no serializer key. */
    undefined field56_0x1a0[8]; /* Last 8 bytes of the 0x1a8 allocation: zeroed as a qword by createSprite_ 0x1402dfc60 and Sprite_ConstructorDefault 0x1402ddcb0; no read, no serializer key, no destruction. */
};

struct b2StackAllocator { /* Stack allocator embedded at b2World+0x80 (b2StackAllocator_Allocate 0x1403226f0, reset 0x1403226d0). Length 0x19218 is a proven member extent: the last field m_index is the int32 at +0x19210, and the world's flags member starts at world+0x19298 = +0x19218, so exactly 4 bytes of tail padding follow m_index. Its backing buffer is inline (a 0x19000-byte array, i.e. 102400 bytes), so entries hand out this+m_allocation; requests that do not fit fall back to b2Alloc. */
    undefined m_data[102400]; /* Inline stack buffer, b2_stackSize = 0x19000 bytes; Allocate hands out this+m_allocation and grows the running allocation by the request size. */
    int m_allocation; /* int32 bytes currently handed out of m_data; reset to 0 by 0x1403226d0 and incremented in Allocate. */
    int m_totalAllocation; /* int32 cumulative bytes requested (incremented by every Allocate regardless of source); the value m_maxAllocation tracks. */
    int m_maxAllocation; /* int32 high-water mark of m_totalAllocation; Allocate keeps max(m_totalAllocation, m_maxAllocation) here, reset zeroes it. */
    undefined _pad_1900c[4]; /* Alignment gap before the 16-byte entry records; no access. */
    undefined m_entries[512]; /* 32 record slots of 16 bytes each (stride proven by Allocate: (index + 0x1901) * 16). Each record is {void* data @+0, int32 size @+8, bool heapAllocated @+0xc}; left as undefined bytes here, see unresolved.md. */
    int m_index; /* int32 entry index; incremented by Allocate, reset to 0 by 0x1403226d0. */
    undefined _pad_19214[4]; /* Tail padding; m_index ends at +0x19214 and the next world member is at +0x19218. */
};

struct b2ContactManager { /* Contact bookkeeping embedded at b2World+0x192a0 (b2ContactManager_Construct 0x140321d50, Collide 0x140321f60, Destroy 0x140322100, FindNewContacts 0x140322210). Length 0x80 is a proven member extent - the world's m_bodyList follows at world+0x19320. The broadphase is EMBEDDED at +0 (not a pointer): the constructor's first act is b2BroadPhase_Construct on this. Its 0x58-byte layout is not modelled yet. */
    undefined m_broadphase[88]; /* Embedded b2BroadPhase, constructed in place (b2ContactManager_Construct's first act is b2BroadPhase_Construct on this). Collide 0x140321f60 resolves each contact proxy through body+0x28 (node array, stride 0x20, int32 at node+0x1c) and runs its overlap test on the stride-0x28 array whose base is this+0x8 (floats at +0/+4/+8/+0xc). Field layout not modelled - see unresolved.md. */
    void *m_contactList; /* b2Contact* head of the contact list (contacts link at b2Contact+0x10 prev / +0x18 next). Cleared by the constructor, walked by Collide, head-unlinked by Destroy, walked by Solve/SolveTOI. */
    int m_contactCount; /* int32 contact count: cleared by the constructor, decremented by Destroy, and passed to b2Island_Construct as the contact capacity (world+0x19300 in Solve). */
    undefined _pad_19304[4]; /* Alignment gap between the int32 count and the 8-aligned pointers; no access. */
    void *m_contactFilter; /* b2ContactFilter*: constructor installs the default table &PTR_PTR_1403c2e10, b2World_SetContactFilter (0x14031ad70) overwrites it via world+0x19308, and Collide calls its virtual +8 slot (ShouldCollide) with the two bodies. */
    void *m_contactListener; /* b2ContactListener*: constructor installs &PTR_PTR_1403c2e18, b2World_SetContactListener (0x14031ad80) overwrites it via world+0x19310, Collide passes it to b2Contact_Update and Destroy calls its virtual +0x10 slot. */
    struct b2BlockAllocator *m_allocator; /* b2BlockAllocator* cleared by the constructor and set by b2World's constructor to the world base (0x14031a694), i.e. &world->m_blockAllocator; Destroy passes it to b2Contact_DestroyDispatch. */
};

struct b2Filter { /* b2Filter: the three collision-filter values, category bits / mask bits / group index. Length 6 is the proven member extent: b2Fixture_Construct 0x140320b00 writes the dword 0xffff0001 at +0 and the word 0 at +4, b2Fixture_Create 0x140320b30 copies a dword from def+0x1e and a word from def+0x22, and in b2Fixture the byte that follows (+0x3a) is m_isSensor, so the filter cannot be longer. It is declared as a 6-byte type even though a C++ compiler would align the enclosing struct to 8 for the next pointer. */
    ushort categoryBits; /* b2Fixture_Construct stores the dword 0xffff0001 at +0 (low half 0x0001 here, high half 0xffff at +2), i.e. the default category 1; b2Fixture_Create copies def+0x1e. */
    ushort maskBits; /* High half of the same dword: 0xffff by default. */
    short groupIndex; /* Written as a 16-bit store of 0 by b2Fixture_Construct (fixture+0x38) and copied from def+0x22 as a word by b2Fixture_Create. Signed: Box2D uses negative group indices to force non-collision. */
};

struct b2Fixture { /* Box2D b2Fixture: the shape instance a b2Body owns, and the type of Body.b2f (+0x168) and Body_CreateFixture's result. Not polymorphic - b2Fixture_Construct 0x140320b00 puts a float (density) at +0, not a vtable pointer - so there is no vfTable field. Length 0x48 is exact, not a lower bound: b2Body_CreateFixture 0x140319db0 allocates 0x48 with b2BlockAllocator_Alloc and b2Body_DestroyFixture 0x140319e80 frees 0x48. The field order comes from the constructor's initialisation order, the field-by-field copy in b2Fixture_Create 0x140320b30, and the users listed per field. m_body stays void * because b2Body is owned by the sibling b2body batch and cannot be referenced before it exists; everything else in the record is typed. */
    float m_density; /* b2Fixture_Create stores def+0x18 (the def's density) with the first store of the function; Body_SetDensity 0x140051c40 writes Body_GetFixtureDensity(this)*0.05 through *(float *)Body.b2f; b2Body_CreateFixture tests 0.0 < this value to decide whether to recompute mass data. */
    undefined field1_0x4[4]; /* Alignment padding before the 8-byte m_next: the constructor zeroes only 4 bytes at +0 and the qwords from +8 on, and no function accesses +4. */
    struct b2Fixture *m_next; /* Singly linked list of the body's fixtures. Zeroed by b2Fixture_Construct (qword at +8) and b2Fixture_Create; b2Body_CreateFixture links it as fixture->m_next = body->m_fixtureList; b2Body_DestroyFixture unlinks by rewriting the predecessor's m_next and then zeroes the destroyed fixture's. */
    struct b2Body *m_body; /* b2Body* owning this fixture. b2Fixture_Create 0x140320b30 stores its body argument here and b2Body_CreateFixture 0x140319db0 then links the fixture into that body's list; b2Fixture_Refilter and b2Body_ResetMassData dereference it; Body_TestPoint 0x14004a8b0 passes *(fixture+0x10)+0xc (the body's m_xf) to the shape's TestPoint. Was void* only while /_Box2D/b2Body did not exist. */
    struct b2Shape *m_shape; /* Owned, cloned shape. b2Fixture_Create calls the def shape's vtable slot 1 (Clone) and stores the result here; b2Fixture_CreateProxies, Synchronize and Refilter dispatch through it; b2Fixture_Destroy destroys it via slot 0 and frees it with the per-type size before zeroing the field. */
    float m_friction; /* Copied from def+0x10 by b2Fixture_Create (param_1[8] = *(def + 0x10)). */
    float m_restitution; /* Copied from def+0x14 by b2Fixture_Create (param_1[9]). */
    struct b2FixtureProxy *m_proxies; /* Retyped now that b2FixtureProxy exists (the type was created with void * at +0x28 in the same batch, because the two records reference each other and a type expression cannot name a datatype that does not exist yet). */
    int m_proxyCount; /* Number of broad-phase proxies, i.e. the shape's child count. b2Fixture_Create zeroes it; b2Fixture_CreateProxies stores the shape's GetChildCount (slot 2) result here and bounds its loop with it; b2Fixture_DestroyProxies and Synchronize walk it and DestroyProxies resets it to 0. */
    struct b2Filter m_filter; /* Default category 1 / mask 0xffff / group 0 is written by b2Fixture_Construct as one dword at +0x34 plus a word at +0x38; b2Fixture_Create copies the same dword+word from def+0x1e and def+0x22. */
    byte m_isSensor; /* Single byte copied from def+0x1c by b2Fixture_Create (*(undefined1 *)(fixture + 0x3a)). Cleared by the constructor's qword store at +0x38. */
    undefined field11_0x3b[5]; /* Padding between m_isSensor and the 8-byte-aligned m_userData at +0x40; no function reads or writes 0x3b..0x40. */
    void *m_userData; /* Box2D's per-fixture user pointer. b2Fixture_Create stores def+0x8 (the fixture def's userData); b2Fixture_Construct zeroes the qword at +0x40. Highfleet sets it to the owner Body (see Body_CreateFixture's def construction), but the field is Box2D's generic slot, so it stays void *. */
};

struct DLL<Node> {
    struct DLL<Node> *next;
    struct DLL<Node> *prev;
    struct Node *data;
};

struct b2Shape { /* Abstract Box2D shape base: the polymorphic target of b2Fixture.m_shape (fixture+0x18). Length 0x10 is exact rather than a lower bound: m_type and m_radius fill 0x08..0x10, and both concrete subclasses put their first own member at +0x10 (b2PolygonShape.m_centroid, copied from source+0x10 by b2PolygonShape_Clone 0x140318a00; b2CircleShape.m_p, read at +0x10/+0x14 by b2CollideCircles 0x140330f30), so the base cannot be larger either. It is never allocated on its own - its vtable 0x140352998 has Thunk_PureCall 0x1403365ac in slots 1..6. Modelled subclasses: b2PolygonShape (0xa0) and b2CircleShape (0x18). Not modelled here: b2EdgeShape (0x38, b2EdgeShape_Clone 0x140333b80) and b2ChainShape (0x30, the type-3 free size in b2Fixture_Destroy). */
    void *vfTable; /* 7-slot vtable. Abstract base table 0x140352998: slot 0 = 0x140018bd0 (destructor), slots 1..6 = Thunk_PureCall 0x1403365ac. Concrete polygon table 0x1403529d8 (installed by b2PolygonShape_Clone 0x140318a1c and by the stack shape in Body_CreateFixture 0x14004b66x): slot 0 = 0x140018ba0, 1 = 0x140318a00 Clone, 2 = 0x1403198c0 GetChildCount, 3 = 0x140319bc0 TestPoint, 4 = 0x1403198d0 RayCast, 5 = 0x140318b20 ComputeAABB, 6 = 0x140319180 ComputeMass. Slot numbers are confirmed by the call sites: +8 Clone (b2Fixture_Create), +0x10 GetChildCount and +0x28 ComputeAABB (b2Fixture_CreateProxies), +0x18 TestPoint (Body_TestPoint), slot 0 destructor (b2Fixture_Destroy). 0x1403529d8 is b2PolygonShape by RTTI: its CompleteObjectLocator 0x140379a18 names .?AVb2PolygonShape@@. */
    enum b2ShapeType m_type; /* Shape kind. b2Fixture_Destroy 0x140320cb0 reads it as an int at +8 and frees 0x18 / 0x38 / 0xa0 / 0x30 for 0 / 1 / 2 / 3; b2PolygonShape_Clone 0x140318a2a stores 2, b2EdgeShape_Clone 0x140333bb8 stores 1; b2Contact_Create 0x140325b94+ indexes its 4x4 contact factory table by (typeB*4 + typeA), where index 0 is circle+circle and index 10 is polygon+polygon. */
    float m_radius; /* Collision margin. b2PolygonShape_Clone stores 0x3c23d70a (0.01f) here and copies it from source+0xc; b2PolygonShape_ComputeAABB adds it to all four box sides; b2CollideCircles sums the two shapes' +0xc values. */
};

struct Link { /* Non-owning native link header (24 bytes). Appears three times inside Node (master 0x80, unnamed 0x98, owner 0xB0) and as Link[4] at Profile+0x48; allocation size 0x18 is confirmed by __eh_vector_constructor_iterator_ in Profile::Profile 0x140289530 and by Link_InitDefault/Link_InitBaseFields call sites writing [rcx]=&LinkVFTABLE, [rcx+8]=0, [rcx+0x10]=0. */
    struct LinkVFTABLE *vfTable; /* LinkVFTABLE 0x140352310, one slot (Relink 0x140195010). Node::Relink 0x140280c70 calls (this->master).vfTable[0](&this->master, newNode); Frame_BuildLinkList 0x1400458c0 stores &LinkVFTABLE into a stack Link before Link_CopyConstructor 0x140194b80; the inline initialiser 0x140185530 writes it to every Link of Profile::links. */
    struct Node *node; /* Tracked Node, which may be the zero-offset base of a derived Body/Missile/Creature. SetLink 0x140194de0 is the only writer: it compares the old value, calls RemoveNodeLink/AddNodeLink to keep the node's own linkList (Node+0x50) consistent and stores the new pointer. Node::Relink 0x140280c70 checks (child->master).node == this. logdot/highfleet-rs calls this member target. */
    longlong id; /* Saved identifier: a copy of the tracked node's m_id (Node+0x78) taken by SetLink 0x140194de0 (this->id = this->node->m_id) and reset to 0 when the link is unbound. Node::SerializeHeader writes it as "m_master_id" from this+0x80 and as "m_owner_id" from this+0xB0; Node deserialize assigns master.id from m_master_id. logdot/highfleet-rs calls this member saved_id. */
};

struct Node { /* Node (1.163). 296 bytes; the inherited ISerializable prefix is nested as base. Parent of Body, Missile, NPC, Sprite, Creature. */
    struct ISerializable base; /* Inherited ISerializable prefix, 65 bytes, flattened members: vfTable(0x00), classname(0x08, EscadraName), code(0x28, EObjectCode), properties(0x30), propertyCount(0x38), serialization gate byte(0x40). Pass 2 convention: the parent is one nested field, never re-listed here. Node's own vtable pointer is base.vfTable: Node::Node 0x14027f200 installs &NodeVFTABLE (data 0x140372a40) over the ISerializable one, and every Node/Body slot call (e.g. Node::add 0x14027f970 -> vfTable->add) reads slot 10 of that table. */
    int state; /* 4-byte node state; every access is 4 bytes. 0 = dead/queued (SetStatePushDeadList 0x140281330 stores any new value and pushes the node on DeadNodeList 0x143a2de10 when it becomes 0; Node_Destructor 0x14027f310 unlinks it again when state==0), 1 = default (Node_InitDefaults 0x1402804b0 MOV dword [RBX+0x48],1; SerializeHeader 0x1402810a0 omits "m_state" while it is 1), 2 = active (Node::add 0x14027f970 sets it). 0x140005e60 (slot 15) tests state > 1; KillAndQueueDead 0x1402805e0 zeroes it and queues the node. No enum: values above 2 have no evidenced name. */
    undefined4 field2_0x4c; /* Unidentified 4-byte slot between state and linkList. Node_InitDefaults 0x1402804b0 does not touch it and no analysed Node or Body function reads or writes it; the reference layout also leaves 0x4c..0x50 uninterpreted. */
    struct DLL<Link> *linkList; /* Sentinel head of the DLL of Links that point at this node. Node::Node 0x14027f200 allocates New(0x18), makes it self-linked (next=prev=self) and stores it here. KillAndQueueDead 0x1402805e0 walks it while linkCount != 0 and SetLink(...,0)s each cell's data; Node_Destructor frees every cell and the head. */
    longlong linkCount; /* Element count of linkList (0x50). KillAndQueueDead 0x1402805e0 loops "while (*(longlong*)(this+0x58) != 0)"; same count shape as propertyCount (0x38), childrenNumber (0x108) and jointNumber (0x118). */
    struct DLL<Node> *allNodesCell; /* This node's own cell (a 0x18 {next,prev,data} cell, data = this) inside the global node registry, not a list head. Node_InitDefaults 0x1402804b0 pushes New(0x18) before the head of the global at 0x143a2ddf8 ([+0x08] is its tail), increments the count at 0x143a2de00 and stores head->prev here (MOV [RBX+0x60],RAX at 0x1402805a3). Node_Destructor 0x14027f310 reads it (MOV RCX,[RBX+0x60], 0x14027f486), unlinks prev/next, DECs 0x143a2de00, free()s the cell and zeroes the field. DLL<Node> element type is proven: the cell's third qword is this. */
    int field6_0x68; /* int initialized to -1 by Node_InitDefaults (MOV dword ptr [RBX+0x68],0xffffffff at 0x140280535); no analysed code reads or rewrites it, so neither a name nor a meaning is evidenced. The reference layout groups 0x60..0x78 as uninterpreted state. */
    undefined field7_0x6c[4]; /* Padding after the unidentified int at 0x68; m_itt (8-byte) starts at 0x70 and no access touches 0x6c..0x6f. */
    struct DLL<Node> *m_itt; /* Iterator cell: this node's element inside its master's children list (not a list head). Node::add 0x14027f970 stores the freshly linked cell here and reads the sibling's cell to insert before/after it; Node::verifyNodeRemoval 0x140280dc0 reads data = cell->data, checks data->m_id == this->m_id, unlinks and frees the cell, then clears the child's m_itt and master link. Named by the fatal messages "invalid m_itt" / "wrong m_itt". Runtime-only: the member deserializer 0x14027fc70 has no m_itt branch. */
    longlong m_id; /* Serialized as "m_id". Assigned by AssignRandomId 0x140280840 when zero; parsed with _atoi64 by the member deserializer 0x14027fc70. Node::add 0x14027f970 logs "Node::add executed for the zero id node." when the parent id is 0. */
    struct Link master; /* Link to the parent node; its id serializes as "m_master_id" (SerializeHeader 0x1402810a0) and is parsed into master.id by 0x14027fc70. Set by SetLink(&node->master, parent) in Node::add 0x14027f970; Node::Relink 0x140280c70 dispatches through master.vfTable slot 0; Node_Destructor frees it via freeLinkMemory_. */
    struct Link link2; /* Second Link of the node whose application-level role is still unknown (not serialized). Body 0x1400477f0 keeps it pointed at owner (ReassignLinkNode(this+0x98, this+0xb0)) every update. */
    struct Link owner; /* Link to the owning node; its id serializes as "m_owner_id" and is parsed into owner.id by 0x14027fc70. Node_CollectChildrenByOwnerId 0x1402801c0 matches children by owner.id; Body 0x1400477f0 clears the owner link once the owner timer (0xf4) expires. */
    struct EscadraName name; /* Serialized as "m_name" (SSO string: 16 chars, length at +0x10, maxLength at +0x18 — confirmed at 0xc8/0xd8/0xe0 by Node_FindByName 0x1402802b0 and Node::Reflect 0x140280bb0). Copied from PTR_DAT_1403c1778 by Node_InitDefaults; replaced through CopyEscadraName by 0x14027fc70. Slot 43 (0x140005e20) copies this field out. */
    int nodeType; /* Serialized as "nodeType", default 0: SerializeHeader 0x1402810a0 writes it when non-zero and 0x14027fc70 parses it with atoi. No enum: the value set is not evidenced. */
    bool reflected; /* Reflect-pass flag (1 byte: MOV byte [RBX+0xec],SIL at 0x140280509). Node::Reflect 0x140280bb0 sets it before walking children; Node_NotifyChildren98 0x14027fc10 clears it before calling slot 0x98 on each child; Node::add reflects a newly added child immediately when the parent has it set. The name describes the role — no symbol or log string supplies one. */
    undefined field16_0xed[3]; /* Padding between the reflect flag (0xec) and the float pair at 0xf0. */
    float desowningTime; /* Serialized as "m_desowning_time", default 0.75: SerializeHeader writes it when != the default and 0x14027fc70 parses it with atof; Node_InitDefaults stores 0x3f400000 over 0xf0..0xf7 (MOV qword [RBX+0xf0],0x3f400000 at 0x140280517), which also zeroes 0xf4. */
    float desowningTimer; /* hypothesis: remaining desowning hold time, ticked per frame; no symbol or log string names it. Body update 0x1400477f0 subtracts dt, clamps at 0 and, once it is 0, clears the owner link (0xb0) if owner.node != this; Node_CollectChildrenByOwnerId 0x1402801c0 only collects children whose 0xf4 == 0.0f. Default 0.0f (zeroed with desowningTime by the 0xf0 qword store); the value that starts the countdown is set by no analysed function, so the role is inferred from these two readers, not from a writer. */
    int field19_0xf8; /* int zeroed by Node_InitDefaults (MOV dword ptr [RBX+0xf8],ESI at 0x140280522); no analysed Node or Body function reads or writes it, so neither a name nor a meaning is evidenced. */
    undefined field20_0xfc[4]; /* Padding after the unidentified int at 0xf8; children (8-byte) starts at 0x100. */
    struct DLL<Node> *children; /* Sentinel head of the child-node DLL; serialized as "m_children". Created self-linked by Node::Node and walked by Node::add, Node::Load 0x1402807e0, RecursiveSearchChildren 0x140280370, Node_FindByName 0x1402802b0, Node::Reflect and the ChildCall* broadcasts; Node_Destructor destroys each child through its vtable slot 0. */
    longlong childrenNumber; /* Element count of children (0x100); guards every child walk (e.g. "childrenNumber != 0" in RecursiveSearchChildren) and is incremented per New(0x18) cell in Node::add. Serialized default 0. */
    struct DLL<Joint> *joints; /* the head cell of the circular list of this node's Joints (serialized as m_joints), element count in jointNumber at 0x118. The element type is /_Joint/Joint (0x118 bytes, allocation new(0x118)), not Property: Node::Relink 0x140280c70 walks the cells (element at cell+0x10) and calls [element vfTable + 0x40] = Joint_Relink 0x140194080, and Node_Destructor 0x14027f310 destroys the elements through their own deleting destructor; see instructions 0x140280d80-0x140280d98 and 0x14027f3xx. copyNode_ 0x14027f620 copies each joint and re-binds it with SetLink(copy+0x50, node). A 16-byte inline SentinelList<Joint> header would model the same bytes as joints+jointNumber together (the reference layout calls it SentinelList); kept as pointer+count here to preserve the applied Node shape. */
    longlong jointNumber; /* Element count of joints (0x110): Node_Destructor walks the DLL while it is non-zero and decrements per freed cell; Node::Relink iterates it; SerializeHeader writes m_joints only when it is non-zero; copyNode_ clears it with the list. */
    undefined field25_0x120[8]; /* 8 trailing bytes. Only byte 0 is written anywhere: Node_InitDefaults does MOV byte ptr [RBX+0x120],SIL at 0x140280528, so at least 1 byte is a real member whose extent is unknown; nothing accesses 0x121..0x127. jointNumber ends at 0x120 and the class ends at 0x128. */
};

struct CVec<int> { /* Native three-pointer vector header (24 bytes) with 4-byte int elements, i.e. the game's CVec<i32>. Element stride 4 is proven twice: Body::SerializeHeader 0x14004f010 streams m_logic_editor/m_spasmcode through the int-vector ostream operator and counts (end - begin) >> 2; Profile's m_arguments is bound to VIProperty 0x140354b88 whose viProperty_SerializeInts 0x140191430 counts and reads ints at stride 4. */
    int *begin; /* first element slot of the owned allocation; the allocation is freed by the vector, the pointed-to objects are not owned */
    int *end; /* one past the last initialized element; the element count is (end - begin) / element size */
    int *capacity_end; /* one past the allocated capacity; reallocation grows through the game's own vector helpers */
};

struct b2Body { /* Box2D rigid body (b2Body*), as compiled into Highfleet 1.163: the datatype of Body.b2b (offset 0x178 of /_Body/Body). Exactly 184 bytes (0xB8), NOT a lower bound. Three independent proofs of that number: (1) b2World_CreateBody 0x14031a760 requests it from the block allocator - MOV EDX,0xb8 @0x14031a789, CALL b2BlockAllocator_Alloc @0x14031a78e; (2) b2World_DestroyBody 0x14031a910 frees with the same size - MOV R8D,0xb8 @0x14031abd3 before CALL b2BlockAllocator_Free, and a mismatched free size would corrupt the allocator's size-class free list; (3) the constructor b2Body_Ctor 0x140319c50 initialises its highest member at 0xB0 with an 8-byte store (MOV qword ptr [RBX+0xb0],RAX @0x140319d7a, b2BodyDef.userData), which ends exactly at 0xB8. Box2D allocates its bodies itself, so there is no game-side New(0x..) immediate to cite; the allocator serves a size class >= the requested size, which is why the free-site argument and the member extent carry the claim rather than the block granularity. Layout derived from the binary only: the constructor's b2BodyDef -> member data flow (the b2BodyDef is visible field by field in Body_CreateB2Body 0x14004b330), cross-checked against b2Body_SetTransform 0x14031a290, b2Body_SetType 0x14031a3b0, b2Body_SetEnabled 0x14031a190, b2Body_SetAwake 0x140019500, b2Body_ResetMassData 0x140319f80, b2Body_ApplyLinearImpulse 0x140018c40, b2Body_ShouldCollide 0x14031a510, b2Body_SynchronizeFixtures 0x14031a550, b2Body_CreateFixture 0x140319db0, b2Body_DestroyFixture 0x140319e80, b2World_CreateBody/DestroyBody, b2World_Solve 0x14031ada0, b2World_CreateJoint 0x14031a7e0 and b2Island_Solve 0x140323be0. b2Vec2 reuses the database's /auto_structs/Vec2 (identical 8-byte {float x; float y;}) instead of a duplicate b2Vec2. Members use Box2D's own m_camelCase names and are flattened with their sub-record as prefix (m_xf_p, m_sweep_c, ...) rather than inventing b2Transform/b2Rot/b2Sweep datatypes from an unverified sub-layout. */
    int m_type; /* b2BodyType, 4 bytes. b2Body_Ctor 0x140319c50 copies b2BodyDef.type ([RDX+0x0]) to [RBX+0x0]: MOV EAX,[RDI] @0x140319d49, MOV [RBX],EAX @0x140319d4b. CMP EAX,0x2 @0x140319d4d then selects the initial mass, so 2 = dynamic and 0 = static; b2World_Solve 0x14031ada0 skips bodies whose *body == 0, b2Body_ApplyLinearImpulse 0x140018c40 acts only when *body == 2, b2Body_SetType 0x14031a3b0 compares against and rewrites it, b2Body_ShouldCollide 0x14031a510 tests == 2. Only 32-bit accesses were found. */
    ushort m_flags; /* 2-byte bit flags. b2Body_Ctor zeroes the word (MOV word ptr [RCX+0x4],SI @0x140319c64) and then ORs in one bit per b2BodyDef boolean: 0x4 <- def+0x24 allowSleep @0x140319c91, 0x2 <- def+0x25 awake @0x140319c9f, 0x10 <- def+0x26 fixedRotation @0x140319c83, 0x8 <- def+0x27 bullet @0x140319c74, 0x20 <- def+0x28 enabled @0x140319cad. The bit meanings are corroborated independently: b2Body_SetAwake 0x140019500 does &=0xfffd / |=2, b2Body_SetEnabled 0x14031a190 does &=0xffdf / |=0x20, b2Island_Solve 0x140323be0 clears 0x2 to put a body to sleep, b2Body_ResetMassData 0x140319f80 tests 0x10 to zero the inertia of a fixed-rotation body. Bit 0x1 is the transient island flag: b2World_Solve 0x14031ada0 clears it for every body in the world body list and sets it while pushing bodies into an island. All accesses are 16-bit, so the field is 2 bytes wide, not 4. */
    undefined field2_0x6[2]; /* Two unaccounted bytes between the flags word and the island index. No instruction touches them: the flags are always manipulated with 16-bit operands (b2Body_Ctor 0x140319c64, b2Body_SetEnabled 0x14031a190, b2Body_SetAwake 0x140019500) and 0x08 with 32-bit ones. */
    int m_islandIndex; /* 4 bytes, the body's slot in the island's body array. Not initialised by the constructor. b2World_Solve 0x14031ada0 assigns it while walking an island: MOV dword ptr [R10+0x8],EAX @0x14031aefb, decompiled as piVar4[2] = bodyCount, immediately after the body is pushed onto the DFS stack and stored into the island's body array at exactly that index. 4-byte width from that store; no other access was found (absence means not found in the ~30 functions inspected, not proof). */
    struct Vec2 m_xf_p; /* b2Transform m_xf starts at 0x0C (16 bytes: translation here, rotation at 0x14). The constructor moves b2BodyDef.position in one 8-byte op: MOVSD XMM0,[RDX+0x4] @0x140319cb9, MOVSD [RCX+0xc],XMM0 @0x140319cbe - a single 8-byte move, which is why this is one Vec2 and not two floats. b2Body_SetTransform 0x14031a290 rewrites it from its 8-byte position argument and passes body+0xC to b2Fixture_Synchronize as the transform; b2Body_SynchronizeFixtures 0x14031a550 does the same. Game-side readers: Body_SyncFromB2 0x140054bf0 (x at +0xC, y at +0x10), Body_GetInertiaAboutOrigin 0x140048440, safeSetBodyPosition 0x1400521f0 (which feeds the current transform back in). */
    float m_xf_q_s; /* Sine of the body angle - first half of the b2Rot stored at 0x14. b2Body_Ctor: CALL __sincosf 0x140334e00 @0x140319cc8, MOVSS [RBX+0x14],XMM0 @0x140319ccd, then SHUFPS XMM0,XMM0,0x1 @0x140319cd2 and MOVSS [RBX+0x18],XMM0 @0x140319cd6 for the cosine. b2Body_SetTransform 0x14031a290 splits the same intrinsic across 0x14 and 0x18 and rotates the local centre with c*[+0x18] - s*[+0x14] and s*[+0x1c] + c*[+0x20], which identifies 0x14 as the sine and 0x18 as the cosine independently of the intrinsic's return convention. 4 bytes (single-precision stores). */
    float m_xf_q_c; /* Cosine of the body angle - second half of the b2Rot at 0x14, written by the MOVSS @0x140319cd6 in b2Body_Ctor. b2Body_SetTransform 0x14031a290 writes 0x14 and 0x18 separately from __sincosf and uses this one as the cosine in the local-centre rotation. Body_SyncFromB2 0x140054bf0 does not read it; it recomputes cos/sin from the sweep angle at +0x38. 4 bytes. */
    struct Vec2 m_sweep_localCenter; /* b2Sweep m_sweep starts at 0x1C and runs 32 bytes (localCenter 0x1C, c0 0x24, c 0x2C, a0 0x34, a 0x38). The constructor zeroes it with one 8-byte store: MOV qword ptr [RBX+0x1c],RSI @0x140319cdb. b2Body_ResetMassData 0x140319f80 accumulates the mass-weighted centre here; b2Body_SetTransform 0x14031a290 rotates it by the body rotation to derive the world centre. Game-side reader: Body_GetInertiaAboutOrigin 0x140048440 uses |localCentre|^2 * mass as the parallel-axis term. */
    struct Vec2 m_sweep_c0; /* Sweep c0, the world centre at the previous step. The constructor writes 0x24 and 0x2C together from the body position: MOVSD XMM0,[RBX+0xc] @0x140319cdf, UNPCKLPD XMM0,XMM0 @0x140319ce4, MOVUPS xmmword ptr [RBX+0x24],XMM0 @0x140319ce8 (16 bytes covering both Vec2s). Rewritten by b2Body_SetTransform 0x14031a290; read by b2Body_SynchronizeFixtures 0x14031a550, which interpolates from it. */
    struct Vec2 m_sweep_c; /* Sweep c, the body's world centre of mass. Written by the constructor's 16-byte store @0x140319ce8 and by b2Body_SetTransform 0x14031a290 / b2Body_ResetMassData 0x140319f80; read as the rotation origin by b2Body_ApplyLinearImpulse 0x140018c40, which crosses (point - c) with the impulse vector to update the angular velocity. Game-side reader: Body_TearOffFromFrame 0x140286100. */
    float m_sweep_a0; /* Sweep a0, the angle at the previous step: MOV EAX,[RDI+0xc] @0x140319cec, MOV [RBX+0x34],EAX @0x140319cef (b2BodyDef.angle). Rewritten by b2Body_SetTransform 0x14031a290; read by b2Body_SynchronizeFixtures 0x14031a550, which calls __sincosf on +0x34 to interpolate the fixtures from the previous angle. 4 bytes. */
    float m_sweep_a; /* Sweep a, the current body angle: MOV EAX,[RDI+0xc] @0x140319cf2, MOV [RBX+0x38],EAX @0x140319cf5. Kept in step with 0x34 by b2Body_SetTransform 0x14031a290 and read by b2Body_SetType 0x14031a3b0; on the game side Body_SyncFromB2 0x140054bf0 copies +0x38 into Body.angle and safeSetBodyPosition 0x1400521f0 passes it straight back into b2Body_SetTransform, which is what identifies it as the body angle. 4 bytes. */
    undefined field12_0x3c[4]; /* 4 bytes at 0x3C that only the constructor writes (MOV dword ptr [RBX+0x3c],ESI @0x140319cf8). No reader or writer was found in the b2Body_*, b2World_*, b2Island_* and b2Fixture_* functions inspected, so the width is proven (a dword store) but the meaning is not, and it stays undefined rather than taking a guessed name. It sits between the sweep and the linear velocity. It is deliberately NOT m_sleepTime: that is 0xAC, the value b2Island_Solve 0x140323be0 accumulates and compares with the 0.5 s sleep threshold. */
    struct Vec2 m_linearVelocity; /* b2Vec2 linear velocity: MOVSD XMM0,[RDI+0x10] @0x140319d11, MOVSD [RBX+0x40],XMM0 @0x140319d16 (b2BodyDef.linearVelocity - one 8-byte move). Read and written as a pair: Body_SyncFromB2 0x140054bf0 (+0x40/+0x44 into Body.velocityX/Y), b2Island_Solve 0x140323be0 (integrates it), b2Body_ApplyLinearImpulse 0x140018c40 (adds impulse * invMass from +0x94), b2Body_SetAwake 0x140019500 (8-byte zero store). */
    float m_angularVelocity; /* 4 bytes, angular velocity: MOV EAX,[RDI+0x18] @0x140319d1b, MOV [RBX+0x48],EAX @0x140319d1e (b2BodyDef.angularVelocity). Read by Body_SyncFromB2 0x140054bf0 into Body.angleVelocity, integrated by b2Island_Solve 0x140323be0, updated by b2Body_ApplyLinearImpulse 0x140018c40 as invI (+0x9C) * cross (point - c, impulse). */
    struct Vec2 m_force; /* b2Vec2 accumulated force: constructor MOV qword ptr [RBX+0x4c],RSI @0x140319d3c (8-byte zero). Consumed by b2Island_Solve 0x140323be0, whose velocity integration reads it as (float)piVar3[0x2a] * gravity + (float)piVar3[0x25] * (float)piVar3[0x13], with piVar3[0x2a] = +0xA8 gravityScale, piVar3[0x25] = +0x94 invMass and piVar3[0x13]/[0x14] = +0x4C/+0x50 the two force components (force.y is the piVar3[0x14] term on the next line), all scaled by the step. Cleared with the velocity by b2Body_SetAwake 0x140019500 (the 8-byte store at 0x50 reaches it) and by b2Body_SetType 0x14031a3b0 (qword store at 0x4C). */
    float m_torque; /* 4 bytes, accumulated torque: MOV dword ptr [RBX+0x54],ESI @0x140319d40. Read by b2Island_Solve 0x140323be0, which adds fVar1 * (float)piVar3[0x27] * (float)piVar3[0x15] to the angular velocity, i.e. dt * invI (+0x9C) * torque (+0x54). Cleared with the force by b2Body_SetAwake 0x140019500 and b2Body_SetType 0x14031a3b0. */
    struct b2World *m_world; /* b2World* this body belongs to. b2Body_Ctor 0x140319c50 takes the owning world as its third parameter and b2World_CreateBody 0x14031a760 passes the world it was given; b2Body_ApplyLinearImpulse reads it to reach the world's inverse timestep. Was void* only while /_Box2D/b2World did not exist. */
    struct b2Body *m_prev; /* Previous body in the world's body list, 8 bytes. b2World_CreateBody 0x14031a760 zeroes it: MOV qword ptr [RAX+0x60],0x0 @0x14031a7a1. When the body is prepended, the old head's +0x60 is pointed at it (MOV qword ptr [RCX+0x60],RAX @0x14031a7c0), and b2World_DestroyBody 0x14031a910 unlinks by writing the neighbour's +0x60 (MOV qword ptr [RCX+0x60],RAX @0x14031abad, with RCX loaded from [body+0x68] @0x14031ab98). */
    struct b2Body *m_next; /* Next body in the world's body list, 8 bytes. b2World_CreateBody prepends: MOV qword ptr [RAX+0x68],RCX @0x14031a7b0 with RCX = [world+0x19320], then MOV [world+0x19320],RAX @0x14031a7ca. b2World_DestroyBody walks it (MOV RSI,[RCX+0x68] @0x14031a9d0) and b2World_Solve 0x14031ada0 iterates the whole body list through it. */
    struct b2Fixture *m_fixtureList; /* Head of the body's singly linked fixture list. b2Body_CreateFixture 0x140319db0 prepends with fixture->m_next = body->m_fixtureList; b2Body_DestroyFixture unlinks by rewriting the predecessor; m_fixtureCount at +0x78 counts the chain. Was void* only while /_Box2D/b2Fixture did not exist. */
    int m_fixtureCount; /* 4-byte fixture count: constructor MOV dword ptr [RBX+0x78],ESI @0x140319d88; INC in b2Body_CreateFixture 0x140319db0, DEC in b2Body_DestroyFixture 0x140319e80, zeroed by b2World_DestroyBody (DEC dword ptr [RBP+0x78] @0x14031ab67, MOV [RBP+0x78],R12D @0x14031ab8a). */
    undefined field22_0x7c[4]; /* 4 unaccounted bytes between the 4-byte fixture count at 0x78 and the 8-byte joint-list head at 0x80. No instruction reads or writes them in the functions inspected; the count is accessed with 32-bit and the list heads with 64-bit operands, so nothing overlaps this range. */
    void *m_jointList; /* Head of the body's joint-edge list, 8 bytes. The edge record is visible in the code: other body at +0x0, joint at +0x8, prev at +0x10, next at +0x18. Constructor MOV qword ptr [RBX+0x80],RSI @0x140319cfb. b2World_CreateJoint 0x14031a7e0 splices an edge in (writes body+0x80 and fixes the old head's +0x10), b2World_DestroyBody unlinks both endpoints, b2Body_ShouldCollide 0x14031a510 and b2World_Solve 0x14031ada0 walk it via +0x18. void * because no b2JointEdge/b2Joint datatype exists and joints are outside this batch. */
    void *m_contactList; /* Head of the body's contact-edge list, 8 bytes (edge: other body at +0x0, contact at +0x8, prev at +0x10, next at +0x18; the contact's two fixtures are at +0x60/+0x68). Constructor MOV qword ptr [RBX+0x88],RSI @0x140319d02; cleared by b2Body_SetEnabled 0x14031a190 when a body is disabled; walked by b2Body_DestroyFixture 0x140319e80 and b2World_DestroyBody 0x14031a910, which unlinks each contact. void * because no b2ContactEdge/b2Contact datatype exists and contacts are outside this batch. */
    float m_mass; /* 4 bytes, mass. The constructor writes 1.0 when the type at 0x00 is 2 and 0.0 otherwise: CMP EAX,0x2 @0x140319d4d, MOVSS XMM0,[0x1403524d8] @0x140319d52 (raw bytes 00 00 80 3f = 1.0f, read back with a bytes query), MOVSS [RBX+0x90],XMM0 @0x140319d5f. Recomputed by b2Body_ResetMassData 0x140319f80 (sum of the fixtures' masses, clamped to 1.0 when <= 0); read by Body_UpdateMassFromB2 0x140054b80, Body_GetInertiaAboutOrigin 0x140048440 and b2Island_Solve 0x140323be0. */
    float m_invMass; /* 4 bytes, inverse mass: MOVSS [RBX+0x94],XMM0 @0x140319d67 with the same 1.0/0.0 initial value as 0x90. Written by b2Body_ResetMassData 0x140319f80 as 1/mass; read by b2Body_ApplyLinearImpulse 0x140018c40 (scales the impulse; decompiled as param_1[0x25]) and by b2Island_Solve 0x140323be0. */
    float m_I; /* 4 bytes, rotational inertia about the centre of mass: zeroed by MOV qword ptr [RBX+0x98],RSI @0x140319d6f (one 8-byte store covering 0x98 and 0x9C). Written by b2Body_ResetMassData 0x140319f80 (mass-weighted sum minus the parallel-axis term) and read by Body_GetInertiaAboutOrigin 0x140048440 as the I in mass*|localCentre|^2 + I. */
    float m_invI; /* 4 bytes, inverse rotational inertia: second dword of the 8-byte zero store @0x140319d6f. Written by b2Body_ResetMassData 0x140319f80; read by b2Body_ApplyLinearImpulse 0x140018c40 (scales cross(point - c, impulse); decompiled as param_1[0x27]) and by b2Island_Solve 0x140323be0. */
    float m_linearDamping; /* 4 bytes, linear damping: MOV EAX,[RDI+0x1c] @0x140319d21, MOV [RBX+0xa0],EAX @0x140319d24 (b2BodyDef.linearDamping; Body_CreateB2Body 0x14004b330 passes 0x3d4ccccd = 0.05). Applied by b2Island_Solve 0x140323be0 as the clamp(1 - h*linearDamping, 0, 1) velocity factor. */
    float m_angularDamping; /* 4 bytes, angular damping: MOV EAX,[RDI+0x20] @0x140319d2a, MOV [RBX+0xa4],EAX @0x140319d2d (b2BodyDef.angularDamping, 0.05 from Body_CreateB2Body 0x14004b330). Applied by b2Island_Solve 0x140323be0 to the angular velocity. */
    float m_gravityScale; /* 4 bytes, gravity scale: MOV EAX,[RDI+0x38] @0x140319d33, MOV [RBX+0xa8],EAX @0x140319d36 (b2BodyDef.gravityScale, 1.0 passed by Body_CreateB2Body 0x14004b330 as FLOAT_1403524d8). Scales the gravity vector in b2Island_Solve 0x140323be0. */
    float m_sleepTime; /* 4 bytes, sleep timer in seconds: constructor MOV dword ptr [RBX+0xac],ESI @0x140319d43. b2Island_Solve 0x140323be0 accumulates it per body (piVar3[0x2b] += dt), resets it to 0 while the body is still moving, tracks the island maximum and puts the island to sleep at 0.5 s, at which point it zeroes this field with the velocities; it is also cleared whenever a body is woken - b2World_Solve 0x14031ada0 (piVar4[0x2b] = 0), b2Body_ApplyLinearImpulse 0x140018c40, b2Body_SetAwake 0x140019500. This identification is what rules 0x3C out as the sleep timer. */
    void *m_userData; /* 8 bytes, opaque user data = the owning game Body. The constructor takes it from b2BodyDef.userData: MOV RAX,[RDI+0x30] @0x140319d76, MOV qword ptr [RBX+0xb0],RAX @0x140319d7a. That is the highest offset the constructor initialises, so this member ends exactly at 0xB8; the composite's 184-byte length rests on it together with the 0xB8 Alloc/Free arguments in b2World_CreateBody/b2World_DestroyBody. Body_CreateB2Body 0x14004b330 immediately overwrites it with the game Body it created the physics body for, which is the pointer the game reads back through Body.b2b. */
};

struct CVec<float> { /* Native three-pointer vector header (24 bytes) with 4-byte float elements, i.e. the game's CVec<f32>. Proven on Body.m_sectors: SerializeHeader 0x14004f010 derives the count as (end - begin) >> 2 and prints each element as a float. */
    float *begin; /* first element slot of the owned allocation; the allocation is freed by the vector, the pointed-to objects are not owned */
    float *end; /* one past the last initialized element; the element count is (end - begin) / element size */
    float *capacity_end; /* one past the allocated capacity; reallocation grows through the game's own vector helpers */
};

struct CVec<ISerializable> { /* Native three-pointer vector header (24 bytes: begin, end, capacity_end). This instance holds ISerializable pointers: Body::SerializeProperty 0x1400514d0 walks the header with an 8-byte stride, prints each element's m_code and calls the element's vtable Serialize. Used by Body.routs/slots/sprites and the six Profile object vectors. Same datatype as the former /auto_structs/ISerializableVec, renamed and recategorised by the NativeContainers pass: containers do not belong in /auto_structs (plan.md puts scalars there). */
    struct ISerializable **begin; /* first element slot of the owned allocation; the allocation is freed by the vector, the pointed-to objects are not owned */
    struct ISerializable **end; /* one past the last initialized element; the element count is (end - begin) / element size */
    struct ISerializable **capacity_end; /* one past the allocated capacity; reallocation grows through the game's own vector helpers */
};

struct Joint { /* Joint (1.163), 280 bytes (0x118): the game object that wraps one Box2D joint. Five embedded Links (m_master, m_A, m_B and two links registered on the endpoints), the b2Joint pointer at 0xc8 and the Box2D definition parameters at 0xd0..0x110. Elements of Node.joints. Length proven by operator new(0x118) at 0x1402dbc60 (Body_TryAttachBodies) and in DynNewSerializable 0x1402024e0 for class id 0x200000003, which is exactly the m_code Joint_SetClassInfo 0x140194040 writes. */
    struct ISerializable base; /* inherited prefix; Joint_Constructor 0x140192db0 runs ISerializable::ISerializable 0x14018f4e0 and installs /_Joint/JointVFTABLE 0x140368ba8 at +0 */
    int state; /* serialized as m_state and omitted when it equals 2 (Joint_SerializeHeader 0x1401943b0). 2 = active, written by MakeGlobal_ 0x1401938b0; 0 = queued on the global DeadJointList 0x1439ef238 (Joint_SetDeadFlagAndQueue 0x140194a50, Joint_QueueDead 0x140193970). The destructor only unlinks from the dead list while it is 0. */
    undefined field2_0x4c[4]; /* no analysed function touches 0x4c: not written by Joint_Constructor 0x140192db0 or MakeGlobal_ 0x1401938b0, not copied by Joint_CopyConstructor 0x140192a40, not serialized (0x1401943b0) or deserialized (0x140193160), not read by the destructor 0x140192e40 */
    struct Link master; /* serialized as m_master.id (id at +0x60); copyNode_ 0x14027f620 does SetLink(element+0x50, node) so the link tracks the node that owns the joint. Joint_Relink 0x140194080 calls the Link's own relink slot (Link::Relink 0x140195010) and logs 'ERR: Joint::m_master relink failed with id = %I64i.' */
    struct Link linkA; /* serialized as m_A.id (id at +0x78): first Box2D endpoint. SetLink(joint+0x68, nodeA) in Joint_ConstructorWithNodes 0x140192c10; the node pointer at +0x70 is re-resolved from m_A.id by Joint_Relink 0x140194080 */
    struct Link linkB; /* serialized as m_B.id (id at +0x90): second Box2D endpoint, same shape as linkA */
    struct Link auxLinkA; /* no serializer key. ReassignLinkNode 0x140194d80 copies the target of node A's master Link (nodeA+0x80) into this Link whenever the Box2D joint is (re)built (Joint_CreateB2Joint 0x140193a10, Joint_Relink 0x140194080), which registers the joint in that node's linkList. hypothesis: keeps the joint reachable from the endpoint's parent; not established */
    struct Link auxLinkB; /* no serializer key; same treatment as auxLinkA, for node B (ReassignLinkNode(joint+0xb0, nodeB+0x80)) */
    pointer b2joint; /* created by Joint_CreateB2Joint 0x140193a10 through b2World_CreateJoint and destroyed with b2World_DestroyJoint in the destructor 0x140192e40; the Box2D joint keeps the back pointer at its own +0x78. Its concrete type follows `type` */
    int type; /* serialized as m_type; selects the Box2D joint built by Joint_CreateB2Joint 0x140193a10: 0 = b2DistanceJoint (def type 3), 1 = b2RevoluteJoint, 2 = weld (b2RevoluteJointDef with def type 8), 3 = b2RopeJoint (def type 10); other values create no joint. Deliberately not an enum: these are the game's kind numbers, not Box2D's */
    int renderType; /* serialized as m_render_type; Hull_CreateAntennaChain 0x1401c3d7b sets it to 1 for the antenna links. No reader found, so the meaning beyond the key is unknown */
    float length; /* serialized as m_length. Joint_SetLength 0x140193090 clamps writes to [lengthMin, lengthMax] and mirrors the value into the Box2D joint (distance +0xa4, rope +0x90) scaled by 0.05, i.e. 1 game unit = 0.05 m */
    float lengthMax; /* serialized as m_length_max; upper clamp of Joint_SetLength 0x140193090 */
    float lengthMin; /* serialized as m_length_min; lower clamp of Joint_SetLength 0x140193090 */
    float shiftAx; /* serialized as shiftA_x: endpoint A anchor offset in game units, multiplied by 0.05 in Joint_CreateB2Joint 0x140193a10 */
    float shiftAy; /* serialized as shiftA_y */
    float shiftBx; /* serialized as shiftB_x */
    float shiftBy; /* serialized as shiftB_y: endpoint B anchor offset in game units */
    byte angleEnable; /* serialized as m_angle_enable; raw flag byte (the serializer prints the literal 'true'), copied into b2RevoluteJointDef.enableLimit by Joint_CreateB2Joint 0x140193a10 */
    undefined field19_0xf5[3]; /* alignment between the m_angle_enable byte at 0xf4 and the 4-byte-aligned float at 0xf8; nothing accesses it */
    float angleReference; /* serialized as m_angle_reference; b2RevoluteJointDef.referenceAngle */
    float angleMin; /* serialized as m_angle_min; b2RevoluteJointDef.lowerAngle */
    float angleMax; /* serialized as m_angle_max; b2RevoluteJointDef.upperAngle */
    byte motorEnable; /* serialized as m_motor_enable; raw flag byte. Joint_SetMotor 0x1401949d0 keeps it equal to (torque != 0) and forwards b2RevoluteJoint_EnableMotor */
    undefined field24_0x105[3]; /* alignment between the m_motor_enable byte at 0x104 and the float at 0x108 */
    float motorTorque; /* serialized as m_motor_torque; Joint_SetMotor 0x1401949d0 stores the torque here and forwards it to b2RevoluteJoint_SetMaxMotorTorque for revolute joints (type == 1) */
    float motorSpeed; /* serialized as m_motor_speed; the speed argument of Joint_SetMotor 0x1401949d0, forwarded to b2RevoluteJoint_SetMotorSpeed */
    byte cw; /* serialized as m_cw and omitted when it equals 1; MakeGlobal_ 0x1401938b0 writes a 16-bit 1 at 0x110, i.e. cw = 1 with the next byte cleared. The key name suggests a rotation direction; no consumer found */
    undefined field28_0x111[7]; /* tail of the 0x118 allocation; Joint_CopyConstructor 0x140192a40 copies only the byte at 0x110 and nothing reads 0x111..0x118 */
};

struct DLL<Link> {
    struct DLL<Link> *next;
    struct DLL<Link> *prev;
    struct Link *data;
};

struct b2BlockAllocator { /* Small-block allocator embedded at b2World+0 (b2BlockAllocator_Constructor 0x140320720, b2BlockAllocator_Alloc 0x1403208e0). Length 0x80 is proven twice: the constructor memsets the free-list array with memset(this+2, 0, 0x70), i.e. 0x10..0x80, and the world's next member starts at +0x80. Requests above 0x280 bytes bypass it and go to b2Alloc. */
    void *m_chunks; /* b2Chunk* array (chunk stride 0x10: blockSize int32 at +0, block data pointer at +8). Constructor stores b2Alloc(0x800) here; Alloc grows it by 0x80 chunks with b2Alloc((chunkSpace)*0x10), memcpy and free. */
    int m_chunkCount; /* int32 live chunk count: constructor clears it ((int)this[1] = 0), Alloc increments it after wiring a new chunk. */
    int m_chunkSpace; /* int32 chunk capacity, initialised to 0x80 by the constructor; the chunk buffer is memset to chunkSpace*0x10 bytes. */
    void *m_freeLists[14]; /* 14 per-size-class free lists (sizes 16..224 step 16); zeroed by memset(this+2,0,0x70). Alloc indexes them as this[sizeClass+2] and pops the head block. */
};

struct b2World { /* Global Box2D physics world as implemented in Highfleet 1.163. Length 0x19380 is an allocation site AND a proven member extent: PrepareMainLoop (0x1401ad5a0) allocates exactly New(0x19380) immediately before SuperBigConstructor, and the constructor's last store is the qword at +0x19378 (ends at +0x19380). Layout is this binary's own: block allocator at +0, the 0x19218-byte stack allocator at +0x80, flags at +0x19298 and the contact manager at +0x192a0 - i.e. the broadphase is EMBEDDED in the contact manager, not a world-level pointer. b2Vec2 is represented by the database's existing /auto_structs/Vec2 (8 bytes, x/y floats). Body/joint pointers stay void* until the b2Body/b2Joint owners publish those types; m_debugDraw is the only field whose role is inferred from slot order alone (see its comment). */
    struct b2BlockAllocator m_blockAllocator; /* Constructed in place: CALL 0x140320720 with RCX=this (0x14031a620). Offset 0 is proven from outside: CreateBody 0x14031a78e and b2Joint_Create 0x14031a80f pass the b2World* itself as the b2BlockAllocator* argument, and the world constructor stores this at m_contactManager.m_allocator (0x14031a694). */
    struct b2StackAllocator m_stackAllocator; /* Reset via LEA RCX,[this+0x80]; CALL 0x1403226d0 (0x14031a625..2c); b2World_Solve/SolveTOI pass this+0x80 to b2StackAllocator_Allocate/b2Island_Construct (0x14031add1 LEA R14,[RCX+0x80]). Node-allocator for islands and contact solver; lives at +0x80..+0x19298. */
    uint m_flags; /* uint32 world flags, read-modified-written as a dword. Bit 0 e_newFixture: Step's first act tests it, calls b2ContactManager_FindNewContacts and clears it. Bit 1 e_locked: CreateBody 0x14031a76a-77a, CreateJoint 0x14031a7ea and both destroy helpers test (flags>>1)&1 and bail out when set; Step sets it for the step duration and clears it (0x14031be30..39, AND 0xfffffffd). Bit 2 e_clearForces: constructor writes 4 (0x14031a68a) and Step's tail (0x14031be00 TEST CL,0x4) then zeroes every body's velocity accumulators. */
    undefined _pad_1929c[4]; /* Alignment gap before the 8-aligned contact manager; nothing reads or writes it in the world functions. */
    struct b2ContactManager m_contactManager; /* Constructed in place: LEA RCX,[this+0x192a0]; CALL 0x140321d50 (0x14031a631..38). Every contact-manager helper is called with this+0x192a0 (Collide, FindNewContacts, Destroy). */
    struct b2Body *m_bodyList; /* Head of the world's body list. b2World_CreateBody 0x14031a760 prepends the constructed body here and increments m_bodyCount at +0x19330; b2World_DestroyBody 0x14031a910 unlinks it; b2World_Step walks the chain. Was void* only while /_Box2D/b2Body did not exist. */
    void *m_jointList; /* b2Joint* head of the joint list (joints link at b2Joint+0x10 prev / +0x18 next). Zeroed 0x14031a65e; push-front in CreateJoint 0x14031a81e..843; unlinked in DestroyJoint/DestroyBody; iterated by Solve (clears joint+0x74 island flag). void* until the b2Joint type exists. */
    int m_bodyCount; /* int32 body count: INC at CreateBody 0x14031a7c4, DEC in DestroyBody, and passed to b2Island_Construct as the island body capacity in Solve. */
    int m_jointCount; /* int32 joint count: INC at CreateJoint 0x14031a839, DEC in DestroyJoint and in DestroyBody's per-joint teardown, passed to b2Island_Construct as the joint capacity. */
    struct Vec2 m_gravity; /* b2Vec2 world gravity, stored as one 8-byte copy of the constructor argument (MOVSD XMM0,[RBX]; MOVSD [RDI+0x19338],XMM0 at 0x14031a673..82). Read as the b2Vec2* gravity argument of b2Island_Solve (Solve passes this+0x19338). */
    bool m_allowSleep; /* bool, constructor writes 1 (0x14031a66c). Solve loads it (byte at +0x19340) into the allowSleep argument of b2Island_Solve, which gates the sleep-time accumulation. */
    undefined _pad_19341[7]; /* Alignment gap up to the first pointer after m_allowSleep; no access. */
    void *m_destructionListener; /* b2DestructionListener*: zeroed 0x14031a649, set by b2World_SetDestructionListener (0x14031ad90). DestroyBody calls two of its virtual slots: +8 with a fixture (SayGoodbyeFixture) and +0x10 with a joint (SayGoodbyeJoint). */
    void *m_debugDraw; /* UNPROVEN role, proven width: an 8-byte pointer slot zeroed by the constructor (0x14031a650) and never read or written again by any world function in this batch. It sits exactly between m_destructionListener and m_inv_dt0, which in a stock b2World is m_debugDraw; treat the name as a hypothesis and the slot as an 8-byte reserved pointer. */
    float m_inv_dt0; /* float, zeroed 0x14031a67c. Step computes dtRatio = dt * *(+0x19358) and stores 1/dt back into it after the step. */
    bool m_warmStarting; /* bool, part of the immediate 0x1000101 written at 0x14031a63f. Step copies it into b2TimeStep.warmStarting (+0x14), which b2Island_Solve tests before b2ContactSolver_WarmStart. */
    bool m_continuousPhysics; /* bool, second byte of 0x1000101. Step runs b2World_SolveTOI only when it is set and dt > 0. */
    bool m_subStepping; /* bool, third byte of 0x1000101 (0): SolveTOI returns after one TOI sub-step when it is set instead of looping. */
    bool m_stepComplete; /* bool, fourth byte of 0x1000101 (1). Step only calls b2World_Solve when it is set; SolveTOI and Step rewrite it (0x14031bc1d MOV byte [param_1+0x1935f]). */
    float m_profileStep; /* Perf-profile float, milliseconds: Step stores PerfTimer_ElapsedMs of the whole step here (0x14031be49 MOVSS [RBX+0x19360],XMM0). */
    float m_profileCollide; /* Profile float: elapsed of b2ContactManager_Collide in Step. */
    float m_profileSolve; /* Profile float: elapsed of b2World_Solve in Step. */
    float m_profileSolveInit; /* Profile float: accumulated += the first of the three floats b2Island_Solve writes at out+0xc (its init phase timing). */
    float m_profileSolveVelocity; /* Profile float: accumulated += the float b2Island_Solve writes at out+0x10 (velocity-iteration phase timing). */
    float m_profileSolvePosition; /* Profile float: accumulated += the float b2Island_Solve writes at out+0x14 (position-iteration phase timing). */
    float m_profileBroadphase; /* Profile float: elapsed of b2ContactManager_FindNewContacts at the end of b2World_Solve. */
    float m_profileSolveTOI; /* Profile float: elapsed of b2World_SolveTOI in Step. Last field of the object; the constructor writes the qword at +0x19378, so the object ends at +0x19380. */
};

struct LinkVFTABLE { /* Native vtable of /_Link/Link at 0x140352310. Exactly one virtual slot: 0x140352310 holds Relink 0x140195010 and 0x140352318 holds the RTTI pointer, which is why the next table (AADefenseVFTABLE) starts at 0x140352320. */
    pointer relink; /* Slot 0, Relink 0x140195010: dispatched as link->vfTable[0](link, newNode) by Node::Relink 0x140280c70 and Node_RelinkAndNotify 0x140104950. Saved as a raw pointer; typing it needs the deferred FunctionDefinition edit op. */
};

struct DLL<Joint> { /* Circular doubly-linked list cell (24 bytes) carrying a Joint pointer. Node.joints (0x110) holds the head cell pointer and Node.jointNumber (0x118) the element count; Node::Relink 0x140280c70 walks the cells and calls each element's slot +0x40, Node_Destructor 0x14027f310 destroys and frees them. Same cell shape as every other DLL<T>, which is also what the reference layout calls a SentinelListNode. */
    struct DLL<Joint> *next;
    struct DLL<Joint> *prev;
    struct Joint *data;
};

struct Body { /* Highfleet 1.163 Body (Node-derived physics/render part). 2624 bytes (0xA40): CopyObject 0x1401bfd00 allocates New(0xa40) for class id 0xf and runs createNewBody 0x140015690. Layout seeded from logdot/highfleet-rs v1_163/body.rs and verified against SerializeHeader 0x14004f010, bodySecondaryInit 0x140025240 and copyOverBody 0x140017e70. */
    struct Node base; /* Inherited prefix: non-virtual Body -> Node -> ISerializable -> IObject RTTI chain, all at offset 0. Body_Constructor 0x140015ed0 runs Node::Node and installs BodyVFTABLE 0x140352a30. Node members are not re-listed here (plan rule 2). */
    float positionX; /* serialized as m_position.x; SerializeHeader 0x14004f010 reads float [this+0x128]; Body_Constructor stores the x/y pair with one 8-byte store at 0x128; copyOverBody 0x140017e70 copies 8 bytes at 0x128 */
    float positionY; /* serialized as m_position.y; SerializeHeader 0x14004f010 reads float [this+0x12C] */
    float velocityX; /* serialized as m_velocity.x; SerializeHeader 0x14004f010 reads float [this+0x130]; copied as an 8-byte pair at 0x130 */
    float velocityY; /* serialized as m_velocity.y; SerializeHeader 0x14004f010 reads float [this+0x134] */
    float angle; /* serialized as m_angle; SerializeHeader 0x14004f010 reads float [this+0x138] */
    float angleVelocity; /* serialized as m_ang_velocity; SerializeHeader 0x14004f010 reads float [this+0x13C]; existing name kept */
    undefined field7_0x140[40];
    struct b2Fixture *b2f; /* Box2D fixture of this part, created by Body_CreateFixture 0x14004b530 (b2Body_CreateFixture's result) and released by Body_DestroyPhysics 0x140024f70, which zeroes the qword. Body_TestPoint 0x14004a8b0 reads shape at +0x18 and the body/transform at +0x10 through it; Body_SetDensity 0x140051c40 writes the density through *(float *)b2f and passes *(b2f+0x10) to b2Body_ResetMassData. The game's own reflector names it: "ERR: Body::reflect failed (m_b2f)". Was void * only because no datatype existed. */
    undefined8 field9_0x170;
    struct b2Body *b2b; /* Box2D physics body (b2Body*) of this game Body; source member name m_b2b. 8-byte qword, never serialized, not copied by copyOverBody 0x140017e70; null = part has no physics body (static part parented to a Frame). Created by Body_CreateB2Body 0x14004b330 from b2World_CreateBody: MOV qword ptr [RBX+0x178],RAX @0x14004b4fb (the store just before it puts this Body into the physics body's user data at +0xB0); same store in Body::Reflect 0x14004b010 @0x14004b2ef. Destroyed by Body_DestroyPhysics 0x140024f70: MOV RDX,[RCX+0x178] @0x140024f76 -> b2World_DestroyBody, zeroed @0x140024fcd. Passed to b2Body_SetTransform (safeSetBodyPosition 0x1400521f0 @0x1400522d0), b2Body_SetType (Body_SetDensity 0x140051c40 @0x140051c7c), b2Body_SetEnabled (Creature_EnableBody 0x1400192b0 / Creature_DisableBody 0x140019250). Fields read through it are b2Body offsets: +0x0C/+0x10 position, +0x1C/+0x20 local centre, +0x38 angle, +0x40/+0x44 velocity, +0x48 angular velocity, +0x90 mass, +0x98 inertia (Body_SyncFromB2 0x140054bf0, Body_GetB2AngularVelocity 0x140048030, Body_GetLinearVelocity 0x1400486a0, Body_GetInertiaAboutOrigin 0x140048440, Body_UpdateMassFromB2 0x140054b80, Body_TearOffFromFrame 0x140286100). Source name from the binary's diagnostics: Body::Reflect logs 'ERR: Body::reflect failed (m_b2b)' when CMP [RBX+0x178],0 @0x14004b07f is non-zero, Frame_Reflect 0x14011cbc0 logs the same for the inherited member. Typed b2Body * now that /_Box2D/b2Body exists (184 bytes: the 0xB8 Alloc/Free arguments plus the constructor's last member at 0xB0 ending at 0xB8). 0x170..0x178 and 0x180..0x188 stay undefined. */
    undefined8 field11_0x180;
    int partIndex; /* Not serialized (no serializer key). Runtime definition-table index used by GetStats 0x14002de30: -1 means no definition and the index is range-checked before a pointer-table lookup. 4-byte read confirmed by copyOverBody 0x140017e70 (copies 4 bytes at 0x188). */
    undefined field13_0x18c[4]; /* Repo hole unknown_018ch (0x18C..0x190), alignment gap before the m_oid string. Nothing reads or copies it. */
    struct EscadraName oid; /* serialized as m_oid; SerializeHeader 0x14004f010 writes the string at +0x190 with length at +0x1A0 and capacity at +0x1A8; copyOverBody 0x140017e70 calls CopyString(dst=+0x190, len=+0x1A0). 32-byte EscadraString. Renamed from the previous 'moid'. */
    int b2bstate; /* serialized as m_b2bstate; SerializeHeader 0x14004f010 reads int [this+0x1B0] */
    undefined field16_0x1b4[4]; /* Repo hole unknown_01b4h (0x1B4..0x1B8). */
    struct ISerializable *mesh; /* serialized as m_mesh; SerializeHeader 0x14004f010 prints mesh->m_code (deref at +0x28) and then calls mesh->vfTable[2] (+0x10 = Serialize), so the target is an ISerializable-derived object, not a plain integer. */
    ulonglong meta; /* serialized as m_meta; read as __uint64 [this+0x1C0] and written only when non-zero. */
    ulonglong material; /* serialized as m_material; read as __uint64 [this+0x1C8] and omitted while it equals its default 2. */
    float density; /* serialized as m_density; SerializeHeader 0x14004f010 reads float [this+0x1d0]; copyOverBody 0x140017e70 copies 0x1D0..0x1E4 as five separate 4-byte floats */
    float friction; /* serialized as m_friction; SerializeHeader 0x14004f010 reads float [this+0x1d4] */
    float mass; /* serialized as m_mass; SerializeHeader 0x14004f010 reads float [this+0x1d8] */
    float dragLinear; /* serialized as m_drag_lin; SerializeHeader 0x14004f010 reads float [this+0x1dc] */
    float dragAngle; /* serialized as m_drag_ang; SerializeHeader 0x14004f010 reads float [this+0x1e0] */
    float gravityScale; /* Multiplier on a gravity-like -y acceleration. Body_PreStepUpdate 0x14001d440 adds force (0, mass * float@0x140354934 (-9.82) * this) through vtable +0x178 whenever it is non-zero, i.e. the resulting acceleration is -9.82 * this field. Body initialisation (setCertainBodyFloatVals 0x140049570) zeroes it as part of two qword stores over 0x1DC..0x1EC, so the default is weightless. FireShell 0x1400300d0 stores 1.5 at 0x140032CC9 on the muzzle-flash body it creates; that is the only producer proven to be a Body - other 0x1E4 stores examined were particle/Effect objects. Not serialized and not copied by copyOverBody 0x140017e70, so it is per-instance runtime state. Whether it scales a world gravity or supplies the whole term was not resolved. */
    undefined field26_0x1e8[8]; /* Remainder of the former 0x1E4..0x1F0 hole after the float at 0x1E4 was typed. Body_PreStepUpdate 0x14001d440 also reads 0x1E8 and 0x1EC as floats (an attraction coefficient and a target velocity x) but no name was agreed for this pass. Not serialized and not copied by copyOverBody 0x140017e70. */
    int layer; /* serialized as m_layer; SerializeHeader 0x14004f010 reads int [this+0x1F0]; omitted when it equals 1 */
    undefined field28_0x1f4[8]; /* Repo hole unknown_01f4h (0x1F4..0x1FC), 8 bytes. The saved layout kept only 4 bytes here, so m_bullet, m_isPhysicUpdate and m_center.* were all 4 bytes early. Part of the 56-byte size error. */
    byte bullet; /* serialized as m_bullet; raw flag byte at 0x1FC - SerializeHeader 0x14004f010 reads char and emits the literal 'true', so it is not a Ghidra bool. copyOverBody 0x140017e70 copies 1 byte. */
    undefined field30_0x1fd[7]; /* Remaining unknown region 0x1fd..0x204. The four-byte word at 0x200 is copied by copyOverBody 0x140017e70; it is distinct from the projectile side at 0x204. */
    int side; /* Projectile side identifier. FireShell 0x1400300d0 and BulletImpact 0x140052a80 write their signed side argument here (MOV [RBX+0x204],R14D at 0x140052baf). b2CFilter_ShouldCollide 0x1402858c0 compares it with aircraft and projectile side identifiers to reject same-side collisions. Values originate from Creature alignment signs or AircraftLogic identifiers; exact domain unresolved. No serialization, copyOverBody copy, or constructor initialization found. Descriptive name, not recovered source. */
    byte isPhysicUpdate; /* serialized as m_isPhysicUpdate; raw flag byte at 0x208 emitted as 'true', not a bool. */
    undefined field33_0x209[3]; /* Remaining unknown bytes of the former unknown_0209h region; the bounding radius occupies 0x20c..0x210. */
    float radius; /* Bounding radius. Body_ComputeMeshBounds 0x140054720 computes sqrt((bbox width/2)^2+(bbox height/2)^2), or zero for an absent/degenerate mesh. Used by blast falloff (0x14002cdc0), nearest-part range (0x14004a560), effect sizing and culling. FireShell 0x1400300d0 offsets its muzzle flash by fire_dir*radius. Recalculation is virtual; timing unverified. Not a dedicated muzzle-offset field. */
    float centerX; /* serialized as m_center.x; SerializeHeader 0x14004f010 reads float [this+0x210]; Body_Constructor writes the pair as one 8-byte store at 0x210 */
    float centerY; /* serialized as m_center.y; SerializeHeader 0x14004f010 reads float [this+0x214] */
    struct Vec2 size;
    undefined field38_0x220;
    undefined field39_0x221;
    undefined field40_0x222;
    undefined field41_0x223;
    undefined field42_0x224;
    undefined field43_0x225;
    undefined field44_0x226;
    undefined field45_0x227;
    undefined field46_0x228;
    undefined field47_0x229;
    undefined field48_0x22a;
    undefined field49_0x22b;
    undefined field50_0x22c;
    undefined field51_0x22d;
    undefined field52_0x22e;
    undefined field53_0x22f;
    struct DLL<Joint> *joints; /* DLL head of the Body-level joint list. List_PushBackNode24Unique 0x14004b7e0 walks the list at [this+0x230], compares each node's payload qword at +0x10, and on a miss allocates a 0x18-byte node through New, stores the payload at +0x10 and links it before the sentinel. Grows to +0x238 count in step. Element type Joint (0x118) is a hypothesis from the 0x18-cell/0x10-payload shape plus Joint's relink path, not from the payload's declared type. */
    longlong jointCount; /* Element count of the list at 0x230: List_PushBackNode24Unique 0x14004b7e0 increments it for every accepted node and refuses past 0xaaaaaaaaaaaaaa. The matching unlink path is still unverified: the reported removal helper 0x1400239d0 lies inside the library function deallocate 0x140023990, so that attribution was wrong. */
    undefined field56_0x240[8]; /* Remaining unknown qword at 0x240, zeroed by Body_Constructor. The float alignment at 0x248 is a separate field; this constructor store does not initialize it. */
    float alignment; /* Projectile alignment/side identifier represented as float, not an angle. FireShell 0x1400300d0 and BulletImpact 0x140052a80 write the resolved alignment_override; Creature source is m_alignment at Creature+0xad4. Collision filtering (0x1402858c0, 0x1402849a0) converts it to int for SideIdsSameOrParent 0x140220120. Aircraft callers can pass one identifier both as side at +0x204 and as float here. Initialization and value for non-projectile bodies remain unverified. */
    float refuelCounter; /* serialized as refuelCounter; SerializeHeader 0x14004f010 reads float [this+0x24C]; key has no m_ prefix */
    longlong aimerCreatureId; /* serialized as aimerCreatureId; SerializeHeader 0x14004f010 reads longlong [this+0x250]; 8-byte read */
    byte survivorsPenalty; /* serialized as survivorsPenalty; raw flag byte, not a bool. */
    byte isRightDirection; /* serialized as isRightDirection; raw flag byte, not a bool. */
    undefined field62_0x25a[22]; /* Repo hole unknown_025ah (0x25A..0x270). */
    struct EscadraName shipConvertionError; /* serialized as shipConvertionError; SerializeHeader 0x14004f010 writes the string at +0x270 with length at +0x280 and capacity at +0x288. 32-byte EscadraString (the previous layout typed it undefined8). */
    undefined field64_0x290[40]; /* Repo hole unknown_0290h (0x290..0x2B8). */
    int collisions; /* serialized as m_collisions; SerializeHeader 0x14004f010 reads int [this+0x2B8] */
    undefined field66_0x2bc[4]; /* Repo hole unknown_02bch (0x2BC..0x2C0). */
    float ttl; /* serialized as m_ttl; SerializeHeader 0x14004f010 reads float [this+0x2C0] */
    float ttlDesolveTime; /* serialized as m_ttl_desolvetime; SerializeHeader 0x14004f010 reads float [this+0x2C4] */
    float health; /* serialized as m_health; SerializeHeader 0x14004f010 reads float [this+0x2C8] */
    float healthMax; /* serialized as m_health_max; SerializeHeader 0x14004f010 reads float [this+0x2CC] */
    byte healthLock; /* serialized as m_health_lock; raw flag byte, not a bool. */
    undefined field72_0x2d1[3]; /* Repo hole unknown_02d1h (0x2D1..0x2D4). */
    float contamination; /* serialized as m_contamination; SerializeHeader 0x14004f010 reads float [this+0x2D4] */
    undefined field74_0x2d8[4]; /* Repo hole unknown_02d8h (0x2D8..0x2DC). */
    float explosivePower; /* serialized as m_explosive; SerializeHeader 0x14004f010 reads float [this+0x2DC]; explosive power, not the final HP damage */
    float armorPiercing; /* serialized as m_armorPiercing; SerializeHeader 0x14004f010 reads float [this+0x2E0]; a float, not a flag */
    int explosiveType; /* serialized as m_explosive_type; SerializeHeader 0x14004f010 reads int [this+0x2E4] */
    float explosiveTemperature; /* serialized as m_explosive_temperature; SerializeHeader 0x14004f010 reads float [this+0x2E8] */
    undefined field79_0x2ec[72]; /* Repo hole unknown_02ech (0x2EC..0x334). Live state: Part_Tick 0x140054fb0 reads a 4-byte value at +0x2EC. Not serialized. */
    float burnHp; /* serialized as m_burn_hp; SerializeHeader 0x14004f010 reads float [this+0x334] */
    struct CVec<ISerializable> routs; /* serialized as m_routs. CVec<ISerializable> (begin 0x338, end 0x340, capacityEnd 0x348; SerializeHeader 0x14004f010 reads +0x338/+0x340 and derives the count as (end-begin)/8). Retyped from undefined[24] by the struct-database audit: the container datatype exists (/_Containers), so the previous comment's 'the program has no CVec datatype' reason was stale. */
    struct CVec<ISerializable> slots; /* serialized as m_slots. CVec<ISerializable> at 0x350/0x358/0x360; elements are object pointers (see m_routs for the serializer). The element class may be Joint rather than plain ISerializable - hypothesis recorded in the CVec<ISerializable> elements, not proven. Retyped from undefined[24] by the struct-database audit. */
    ulonglong slotType; /* serialized as m_slot_type; 8-byte value, copied as one qword by copyOverBody 0x140017e70. */
    struct CVec<int> spasmcode; /* serialized as m_spasmcode. CVec<int> at 0x370/0x378/0x380 with 4-byte elements (spasm opcodes). Retyped from undefined[24] by the struct-database audit. */
    undefined field85_0x388[4]; /* Repo hole unknown_0388h (0x388..0x38C). */
    float collisionSensor; /* serialized as m_collision_sensor; SerializeHeader 0x14004f010 reads float [this+0x38C] */
    undefined field87_0x390[48]; /* Remainder of the former 0x390..0x3C4 hole after the float at 0x3C0 was typed. No distinct member is proven in this span. */
    float field88_0x3c0; /* Per-projectile random sample in [0,1), with -1.0 as the unset sentinel. Body initialisation (setCertainBodyFloatVals 0x140049570) stores -1.0. Producers store Math_MaxOfRandomSamples(N) (0x1401af7b0: the maximum of N uniform samples) - FireShell 0x1400300d0 in every ammo case and AircraftLogic_LaunchAAMissile 0x14000f5b0. Projectile_ExplodeAndCluster 0x140032fb0 reads it as a float, keeps it when 0.0 <= value, re-samples otherwise, and copies the same value into every bomblet it spawns. Not serialized and not copied by copyOverBody 0x140017e70. Gameplay meaning is unresolved, so no name is assigned. */
    int logic; /* serialized as m_logic; SerializeHeader 0x14004f010 reads int [this+0x3C4] */
    byte logicActive; /* serialized as m_logic_active; raw flag byte emitted as 'true'. */
    undefined field91_0x3c9[3]; /* Repo hole unknown_03c9h (0x3C9..0x3CC). */
    uint logicState; /* HYPOTHESIS: runtime logic state-machine word. Not serialized (SerializeHeader 0x14004f010 goes from 0x3C8 straight to 0x3D0) and no read or write of 0x3CC was observed anywhere, so both the width and the name come from the reference layout only. Keep as hypothesis until a logic function is seen using it. */
    float logicF1; /* serialized as m_logic_f1; SerializeHeader 0x14004f010 reads float [this+0x3d0] */
    float logicF2; /* serialized as m_logic_f2; SerializeHeader 0x14004f010 reads float [this+0x3d4] */
    float logicF3; /* serialized as m_logic_f3; SerializeHeader 0x14004f010 reads float [this+0x3d8] */
    float logicF4; /* serialized as m_logic_f4; SerializeHeader 0x14004f010 reads float [this+0x3dc] */
    undefined field97_0x3e0[4]; /* Repo hole unknown_03e0h (0x3E0..0x3E4). */
    int logicI1; /* serialized as m_logic_i1; SerializeHeader 0x14004f010 reads int [this+0x3e4] */
    int logicI2; /* serialized as m_logic_i2; SerializeHeader 0x14004f010 reads int [this+0x3e8] */
    int logicI3; /* serialized as m_logic_i3; SerializeHeader 0x14004f010 reads int [this+0x3ec] */
    int logicI4; /* serialized as m_logic_i4; SerializeHeader 0x14004f010 reads int [this+0x3f0] */
    undefined field102_0x3f4[4]; /* Repo hole unknown_03f4h (0x3F4..0x3F8). */
    struct EscadraName logicS1; /* serialized as m_logic_s1; string at +0x3F8 with length at +0x408 and capacity at +0x410 (SerializeHeader 0x14004f010). 32-byte EscadraString. */
    undefined field104_0x418;
    undefined field105_0x419;
    undefined field106_0x41a;
    undefined field107_0x41b;
    undefined field108_0x41c;
    undefined field109_0x41d;
    undefined field110_0x41e;
    undefined field111_0x41f;
    undefined field112_0x420;
    undefined field113_0x421;
    undefined field114_0x422;
    undefined field115_0x423;
    undefined field116_0x424;
    undefined field117_0x425;
    undefined field118_0x426;
    undefined field119_0x427;
    undefined field120_0x428;
    undefined field121_0x429;
    undefined field122_0x42a;
    undefined field123_0x42b;
    undefined field124_0x42c;
    undefined field125_0x42d;
    undefined field126_0x42e;
    undefined field127_0x42f;
    undefined field128_0x430;
    undefined field129_0x431;
    undefined field130_0x432;
    undefined field131_0x433;
    undefined field132_0x434;
    undefined field133_0x435;
    undefined field134_0x436;
    undefined field135_0x437;
    undefined field136_0x438;
    undefined field137_0x439;
    undefined field138_0x43a;
    undefined field139_0x43b;
    undefined field140_0x43c;
    undefined field141_0x43d;
    undefined field142_0x43e;
    undefined field143_0x43f;
    undefined field144_0x440;
    undefined field145_0x441;
    undefined field146_0x442;
    undefined field147_0x443;
    undefined field148_0x444;
    undefined field149_0x445;
    undefined field150_0x446;
    undefined field151_0x447;
    undefined field152_0x448;
    undefined field153_0x449;
    undefined field154_0x44a;
    undefined field155_0x44b;
    undefined field156_0x44c;
    undefined field157_0x44d;
    undefined field158_0x44e;
    undefined field159_0x44f;
    undefined field160_0x450;
    undefined field161_0x451;
    undefined field162_0x452;
    undefined field163_0x453;
    undefined field164_0x454;
    undefined field165_0x455;
    undefined field166_0x456;
    undefined field167_0x457;
    undefined field168_0x458;
    undefined field169_0x459;
    undefined field170_0x45a;
    undefined field171_0x45b;
    undefined field172_0x45c;
    undefined field173_0x45d;
    undefined field174_0x45e;
    undefined field175_0x45f;
    undefined field176_0x460;
    undefined field177_0x461;
    undefined field178_0x462;
    undefined field179_0x463;
    undefined field180_0x464;
    undefined field181_0x465;
    undefined field182_0x466;
    undefined field183_0x467;
    undefined field184_0x468;
    undefined field185_0x469;
    undefined field186_0x46a;
    undefined field187_0x46b;
    undefined field188_0x46c;
    undefined field189_0x46d;
    undefined field190_0x46e;
    undefined field191_0x46f;
    undefined field192_0x470;
    undefined field193_0x471;
    undefined field194_0x472;
    undefined field195_0x473;
    undefined field196_0x474;
    undefined field197_0x475;
    undefined field198_0x476;
    undefined field199_0x477;
    struct Vec2 pivotPos;
    undefined field201_0x480;
    undefined field202_0x481;
    undefined field203_0x482;
    undefined field204_0x483;
    undefined field205_0x484;
    undefined field206_0x485;
    undefined field207_0x486;
    undefined field208_0x487;
    struct Vec2 homePos;
    undefined field210_0x490;
    undefined field211_0x491;
    undefined field212_0x492;
    undefined field213_0x493;
    undefined field214_0x494;
    undefined field215_0x495;
    undefined field216_0x496;
    undefined field217_0x497;
    undefined field218_0x498;
    undefined field219_0x499;
    undefined field220_0x49a;
    undefined field221_0x49b;
    undefined field222_0x49c;
    undefined field223_0x49d;
    undefined field224_0x49e;
    undefined field225_0x49f;
    undefined field226_0x4a0;
    undefined field227_0x4a1;
    undefined field228_0x4a2;
    undefined field229_0x4a3;
    undefined field230_0x4a4;
    undefined field231_0x4a5;
    undefined field232_0x4a6;
    undefined field233_0x4a7;
    undefined field234_0x4a8;
    undefined field235_0x4a9;
    undefined field236_0x4aa;
    undefined field237_0x4ab;
    undefined field238_0x4ac;
    undefined field239_0x4ad;
    undefined field240_0x4ae;
    undefined field241_0x4af;
    undefined field242_0x4b0;
    undefined field243_0x4b1;
    undefined field244_0x4b2;
    undefined field245_0x4b3;
    undefined field246_0x4b4;
    undefined field247_0x4b5;
    undefined field248_0x4b6;
    undefined field249_0x4b7;
    undefined field250_0x4b8;
    undefined field251_0x4b9;
    undefined field252_0x4ba;
    undefined field253_0x4bb;
    undefined field254_0x4bc;
    undefined field255_0x4bd;
    undefined field256_0x4be;
    undefined field257_0x4bf;
    undefined field258_0x4c0;
    undefined field259_0x4c1;
    undefined field260_0x4c2;
    undefined field261_0x4c3;
    undefined field262_0x4c4;
    undefined field263_0x4c5;
    undefined field264_0x4c6;
    undefined field265_0x4c7;
    undefined field266_0x4c8;
    undefined field267_0x4c9;
    undefined field268_0x4ca;
    undefined field269_0x4cb;
    undefined field270_0x4cc;
    undefined field271_0x4cd;
    undefined field272_0x4ce;
    undefined field273_0x4cf;
    undefined field274_0x4d0;
    undefined field275_0x4d1;
    undefined field276_0x4d2;
    undefined field277_0x4d3;
    undefined field278_0x4d4;
    undefined field279_0x4d5;
    undefined field280_0x4d6;
    undefined field281_0x4d7;
    struct Link logicL1Saved; /* serialized as m_logic_l1_saved: a native Link (24 bytes at 0x4D8) whose id member serializes as m_logic_l1_saved.id at +0x4E8 (SerializeHeader 0x14004f010). The previous layout kept only an undefined8 here. */
    struct CVec<int> logicEditor; /* serialized as m_logic_editor. CVec<int> at 0x4F0/0x4F8/0x500: copyOverBody 0x140017e70 runs VectorStride4_InsertRange on it, i.e. 4-byte elements. Retyped from undefined[24] by the struct-database audit. */
    struct CVec<float> sectors; /* serialized as m_sectors. CVec<float> at 0x508/0x510/0x518 (VectorStride4_InsertRange in copyOverBody 0x140017e70). Retyped from undefined[24] by the struct-database audit. */
    undefined field285_0x520[648]; /* Repo hole unknown_0520h (0x520..0x7A8), 648 bytes - the largest unknown region. Live state, not padding: Body_Constructor zeroes qwords at 0x744/0x748/0x750/0x758/0x760, writes eight NaN floats at 0x768..0x788, qwords at 0x788/0x790/0x798 and a dword at 0x7A0; Part_Tick reads 4-byte values at +0x52C, +0x534 and +0x53C. Not serialized. */
    int count; /* serialized as m_count; SerializeHeader 0x14004f010 reads int [this+0x7A8] */
    byte isLoot; /* serialized as is_loot; raw flag byte, not a bool. */
    byte isBlueprint; /* serialized as is_blueprint; raw flag byte, not a bool. */
    undefined field289_0x7ae[1]; /* Repo hole unknown_07aeh (single byte). */
    byte isWheel; /* serialized as is_wheel; raw flag byte, not a bool. */
    byte isLeg; /* serialized as is_leg; raw flag byte, not a bool. */
    undefined field292_0x7b1[71]; /* Repo hole unknown_07b1h (0x7B1..0x7F8). Live state: Body_Constructor initialises two 32-byte EscadraString objects at 0x7B8 and 0x7D8 (SBO byte zeroed at +0x10's neighbour, length 0 at 0x7C8/0x7E8, capacity 0xf at 0x7D0/0x7F0). Candidate split into two EscadraName fields; left raw because no name or key is known. */
    double mdl_fuel; /* serialized as m_mdl_fuel; read as double [this+0x7F8] (SerializeHeader 0x14004f010). Keep the game's own m_mdl_* spelling for this family. */
    float mdl_fss; /* serialized as m_mdl_fss; SerializeHeader 0x14004f010 reads float [this+0x800] */
    int mdl_crew; /* serialized as m_mdl_crew; SerializeHeader 0x14004f010 reads int [this+0x804] */
    int mdl_side; /* serialized as m_mdl_side; SerializeHeader 0x14004f010 reads int [this+0x808] */
    undefined field297_0x80c[44]; /* Repo hole unknown_080ch (0x80C..0x838). Live state: Part_Tick reads 4-byte values at +0x80C, +0x81C, +0x82C and +0x834. */
    float mdl_pump; /* serialized as m_mdl_pump; SerializeHeader 0x14004f010 reads float [this+0x838] */
    float mdl_turbine; /* serialized as m_mdl_turbine; SerializeHeader 0x14004f010 reads float [this+0x83C] */
    undefined field300_0x840[8]; /* Repo hole unknown_0840h (0x840..0x848). The saved layout kept only 4 bytes here, which adds another 4-byte loss to the size error. */
    float mdl_covered; /* serialized as m_mdl_covered; SerializeHeader 0x14004f010 reads float [this+0x848] */
    int weaponType; /* serialized as m_weapon_type; SerializeHeader 0x14004f010 reads int [this+0x84c] */
    int weaponAmmo; /* serialized as m_weapon_ammo; SerializeHeader 0x14004f010 reads int [this+0x850] */
    int weaponAmmoExtra; /* serialized as m_weapon_ammo_extra; SerializeHeader 0x14004f010 reads int [this+0x854] */
    int weaponAmmoAmount; /* serialized as m_weapon_ammo_amount; SerializeHeader 0x14004f010 reads int [this+0x858] */
    int weaponAmmoExtraAmount; /* serialized as m_weapon_ammo_extra_amount; SerializeHeader 0x14004f010 reads int [this+0x85c] */
    undefined field307_0x860[23]; /* Repo hole unknown_0860h (0x860..0x877). Live state: Part_Tick reads 4-byte values at +0x864, +0x86C and +0x874. */
    byte rescueExplosive; /* serialized as m_rescue_explosive; raw flag byte, not a bool. */
    byte rescueFlameable; /* serialized as m_rescue_flameable; raw flag byte, not a bool. */
    byte rescueRadioactive; /* serialized as m_rescue_radioactive; raw flag byte, not a bool. */
    byte rescueToxic; /* serialized as m_rescue_toxic; raw flag byte, not a bool. */
    byte rescueScare; /* serialized as m_rescue_scare; raw flag byte, not a bool. */
    undefined field313_0x87c[8]; /* Repo hole unknown_087ch (0x87C..0x884). Body_Constructor zeroes exactly one qword here, which agrees with the 8-byte extent before isCRTScreen at 0x884. */
    byte isCrtScreen; /* serialized as isCRTScreen; raw flag byte emitted as 'true'. */
    undefined field315_0x885[3]; /* Repo hole unknown_0885h (0x885..0x888). */
    int repairType; /* serialized as repairType; SerializeHeader 0x14004f010 reads int [this+0x888] */
    int repairPos; /* serialized as repairPos; SerializeHeader 0x14004f010 reads int [this+0x88C] */
    byte craftActivated; /* serialized as craftActivated; raw flag byte emitted as 'true'. */
    undefined field319_0x891[39]; /* Repo hole unknown_0891h (0x891..0x8B8), 39 bytes. Live state: Body_Constructor zeroes a vector-like triple at 0x898/0x8A0/0x8A8. The saved layout kept only 3 bytes here, losing 36 of the 56 bytes by which its length is short - this is why every member from m_mask (0x8B8) onward is 56 bytes early in the saved composite. */
    struct Sprite *mask; /* serialized as m_mask. copyOverBody 0x140017e70 deep-copies it with New(0x1A8) + Sprite_CopyConstructor, so the pointee is a Sprite (424 bytes) rather than the plain ISerializable the reference layout lists. HYPOTHESIS: always a Sprite - only Sprite_CopyConstructor was observed. */
    struct CVec<ISerializable> sprites; /* serialized as m_sprites. CVec<ISerializable> at 0x8C0/0x8C8/0x8D0: Body_Constructor zeroes the three words and SerializeHeader 0x14004f010 derives the count from (end-begin)/8. The old DLL<Sprite> type had the same size but the wrong member order (next/prev/data instead of begin/end/capacity). Retyped from undefined[24] by the struct-database audit. */
    int stage; /* serialized as m_stage; SerializeHeader 0x14004f010 reads int [this+0x8D8] */
    undefined field323_0x8dc[16]; /* Repo hole unknown_08dch (0x8DC..0x8EC). Body_Constructor zeroes one qword at 0x8E0. */
    byte meshRender; /* serialized as m_mesh_render; raw flag byte emitted as 'true'. */
    undefined field325_0x8ed[3]; /* Repo hole unknown_08edh (0x8ED..0x8F0). */
    uint meshColor; /* serialized as m_mesh_color; read as uint [this+0x8F0], omitted while it equals the default 0xFF000000 (ARGB). */
    byte maskMesh; /* serialized as m_mask_mesh; raw flag byte emitted as 'true'. */
    undefined field328_0x8f5[3]; /* Repo hole unknown_08f5h (0x8F5..0x8F8). */
    float opacity; /* serialized as m_opacity; SerializeHeader 0x14004f010 reads float [this+0x8F8] */
    undefined field330_0x8fc[16]; /* Repo hole unknown_08fch (0x8FC..0x90C). Live state: copyOverBody 0x140017e70 copies two separate qwords at 0x8FC and 0x904, so the range holds two 8-byte values. */
    float z; /* serialized as m_z; SerializeHeader 0x14004f010 reads float [this+0x90C] */
    undefined field332_0x910[4]; /* Repo hole unknown_0910h (0x910..0x914). */
    int scalemodeMax; /* serialized as m_scalemode_max; SerializeHeader 0x14004f010 reads int [this+0x914] */
    int scalemodeMin; /* serialized as m_scalemode_min; SerializeHeader 0x14004f010 reads int [this+0x918] */
    byte gui; /* serialized as m_gui; raw flag byte emitted as 'true' (not a bool, despite the previous 'isGui'). */
    byte scalable; /* serialized as m_scalable; raw flag byte emitted as 'true'. */
    byte shakeEnabled; /* Nonzero enables fast/slow camera-shake offsets in point projection/unprojection; zero suppresses that object's GUI shake contribution. Mapping helpers inspect the topmost Body in the master chain, not necessarily the immediate child. Defaults set this byte to 1 via the 0x0101 store at +0x91d; the GUI initializer clears it. Previously the single-byte unknown_091eh hole. Descriptive semantic name, not a recovered serializer key: original m_dumpable/m_dummpable spelling remains unverified; the inspected serializer skips this byte. Keep raw byte representation rather than assuming only 0/1. */
    byte issuperlay; /* serialized as m_issuperlay; raw flag byte emitted as 'true'. */
    float scaleX; /* serialized as m_scale.x; SerializeHeader 0x14004f010 reads float [this+0x920]; Body_Constructor zeroes the pair with one 8-byte store */
    float scaleY; /* serialized as m_scale.y; SerializeHeader 0x14004f010 reads float [this+0x924] */
    byte notaproximate; /* serialized as m_notaproximate; raw flag byte emitted as 'true'. */
    byte renderlines; /* serialized as m_renderlines; raw flag byte emitted as 'true'. */
    undefined field343_0x92a[2]; /* Repo hole unknown_092ah (0x92A..0x92C). */
    float lightPow; /* serialized as m_light_pow; SerializeHeader 0x14004f010 reads float [this+0x92C] */
    float lightShiftX; /* serialized as m_light_shift.x; SerializeHeader 0x14004f010 reads float [this+0x930]; copied as an 8-byte pair */
    float lightShiftY; /* serialized as m_light_shift.y; SerializeHeader 0x14004f010 reads float [this+0x934] */
    float lightDirX; /* serialized as m_light_dir.x; SerializeHeader 0x14004f010 reads float [this+0x938]; copied as an 8-byte pair */
    float lightDirY; /* serialized as m_light_dir.y; SerializeHeader 0x14004f010 reads float [this+0x93C] */
    float lightDirectional; /* serialized as m_light_directional; SerializeHeader 0x14004f010 reads float [this+0x940] */
    float shadow; /* serialized as m_shadow; SerializeHeader 0x14004f010 reads float [this+0x944] */
    byte field351_0x948; /* Flag byte at the head of the 0x948 sub-record. Body initialisation (setCertainBodyFloatVals 0x140049570) clears it. Five shell-flash creations set it to 1 immediately after CreateShell_(..., kind -1): FireShell 0x1400300d0, Projectile_ExplodeAndCluster 0x140032fb0, the light-flash spawner 0x14002bb50, Weapon_FlakInterceptScan 0x14002f480 and FX_SpawnExplosionDebris 0x1401c7270. Every access found is one byte wide - mov byte stores, cmp byte ptr [x+0x948],0 tests at 0x140034147 and 0x140034cf6, a cmp byte ptr [x+0x948],bl test in handleAmmoInBattle? 0x14004bed0, and &body->0x948 passed on as a sub-record base. The meaning is not proven; it is not established as a bool. */
    undefined field352_0x949;
    undefined field353_0x94a;
    undefined field354_0x94b;
    undefined field355_0x94c;
    undefined field356_0x94d;
    undefined field357_0x94e;
    undefined field358_0x94f;
    undefined field359_0x950;
    undefined field360_0x951;
    undefined field361_0x952;
    undefined field362_0x953;
    undefined field363_0x954;
    undefined field364_0x955;
    undefined field365_0x956;
    undefined field366_0x957;
    undefined field367_0x958;
    undefined field368_0x959;
    undefined field369_0x95a;
    undefined field370_0x95b;
    struct Vec2 screenPos;
    undefined field372_0x964;
    undefined field373_0x965;
    undefined field374_0x966;
    undefined field375_0x967;
    undefined field376_0x968;
    undefined field377_0x969;
    undefined field378_0x96a;
    undefined field379_0x96b;
    float renderAngle;
    float renderRotMat[4];
    struct Vec2 renderScale;
    float renderScaleMult;
    float computedOpacity;
    undefined field385_0x990;
    undefined field386_0x991;
    undefined field387_0x992;
    undefined field388_0x993;
    undefined field389_0x994;
    undefined field390_0x995;
    undefined field391_0x996;
    undefined field392_0x997;
    undefined field393_0x998;
    undefined field394_0x999;
    undefined field395_0x99a;
    undefined field396_0x99b;
    undefined field397_0x99c;
    undefined field398_0x99d;
    undefined field399_0x99e;
    undefined field400_0x99f;
    undefined field401_0x9a0;
    undefined field402_0x9a1;
    undefined field403_0x9a2;
    undefined field404_0x9a3;
    undefined field405_0x9a4;
    undefined field406_0x9a5;
    undefined field407_0x9a6;
    undefined field408_0x9a7;
    undefined field409_0x9a8;
    undefined field410_0x9a9;
    undefined field411_0x9aa;
    undefined field412_0x9ab;
    undefined field413_0x9ac;
    undefined field414_0x9ad;
    undefined field415_0x9ae;
    undefined field416_0x9af;
    ulonglong floorType; /* serialized as m_floor_type; read as __uint64 [this+0x9B0]. */
    int floor; /* serialized as m_floor; SerializeHeader 0x14004f010 reads int [this+0x9B8] */
    int tileGroup; /* serialized as m_tile_group; SerializeHeader 0x14004f010 reads int [this+0x9BC] */
    int tileScript; /* serialized as m_tile_script; SerializeHeader 0x14004f010 reads int [this+0x9C0] (renamed from the 'titleScript' typo) */
    undefined field421_0x9c4[60]; /* Repo hole unknown_09c4h (0x9C4..0xA00). Live state: Body_Constructor stores &LinkVFTABLE at 0x9C8 and 0x9E8 and zeroes 0x9D0/0x9D8/0x9F0/0x9F8, i.e. two Link-shaped 24-byte objects (vfTable,node,id) at 0x9C8 and 0x9E8. Left raw because their identity is unconfirmed (no serializer key names them). */
    float lightColorR; /* serialized as m_light_color.r; SerializeHeader 0x14004f010 reads float [this+0xA00] */
    float lightColorG; /* serialized as m_light_color.g; SerializeHeader 0x14004f010 reads float [this+0xA04] */
    float lightColorB; /* serialized as m_light_color.b; SerializeHeader 0x14004f010 reads float [this+0xA08] */
    float lightColorA; /* Alpha of the light colour. The four floats 0xA00..0xA0C are written as one 16-byte MOVUPS from a stack {r,g,b,a}: FireShell 0x1400300d0 builds {1.0, 0.9843137, 0.8235294, 1.0}, and 0x14002bb50, 0x14004c7f0-region light-flash code and FX_SpawnExplosionDebris 0x1401c7270 do the same. handleAmmoInBattle? 0x14004bed0 packs it as the most significant byte, ((a*0x100 + r)*0x100 + g)*0x100 + b, for setSpriteFields, which is what fixes it as the alpha. copyOverBody 0x140017e70 copies it as one dword together with lightColorR/G/B. Every observed writer stores 1.0. SerializeHeader 0x14004f010 emits only r, g and b, so this component is never serialized - that omission is why an earlier pass rejected the lightColorA name; the 16-byte store and the ARGB packing settle it. */
    float lightFade; /* serialized as m_light_fade; SerializeHeader 0x14004f010 reads float [this+0xA10] */
    float ambient; /* serialized as m_ambient; SerializeHeader 0x14004f010 reads float [this+0xA14] */
    float tgPrice; /* serialized as m_tg_price; SerializeHeader 0x14004f010 reads float [this+0xA18] */
    undefined field429_0xa1c[4]; /* Repo hole unknown_0a1ch (0xA1C..0xA20). */
    struct AircraftLogic *aircraftLogic; /* serialized as aircraftLogic. copyOverBody 0x140017e70 allocates New(0x1B0) and runs the AircraftLogic constructor on it, so the pointee is an AircraftLogic (432 bytes); type it concretely instead of the reference layout's ISerializable *. */
    float edRotate; /* serialized as m_ed_rotate; SerializeHeader 0x14004f010 reads float [this+0xA28] */
    undefined field432_0xa2c[8]; /* Repo hole unknown_0a2ch (0xA2C..0xA34). Body_Constructor zeroes exactly one qword here, matching the 8-byte extent before m_help_index. */
    int helpIndex; /* serialized as m_help_index; SerializeHeader 0x14004f010 reads int [this+0xA34] (renamed from the 'helpInex' typo) */
    byte focusable; /* serialized as m_focusable; raw flag byte emitted as 'true'. */
    byte dragable; /* serialized as m_dragable; raw flag byte emitted as 'true'. */
    byte slideable; /* serialized as m_slideable; raw flag byte emitted as 'true'. */
    byte wheelable; /* serialized as m_wheelable; raw flag byte emitted as 'true'. */
    byte selectable; /* serialized as m_selectable; raw flag byte emitted as 'true'. */
    byte deletable; /* serialized as m_deletable; raw flag byte emitted as 'true'. */
    undefined field440_0xa3e[2]; /* Repo hole unknown_0a3eh (0xA3E..0xA40), the last two bytes of the 0xA40 allocation. Nothing reads or copies them. */
};

typedef struct BodyVFTABLE BodyVFTABLE, *PBodyVFTABLE;

typedef struct NodeVFTABLE NodeVFTABLE, *PNodeVFTABLE;

struct NodeVFTABLE { /* 140345410 */
    struct ISerializableVFTABLE iSerializableVfTable;
    pointer field1_0x40;
    pointer field2_0x48;
    pointer add;
    pointer field4_0x58;
    pointer field5_0x60;
    pointer field6_0x68;
    pointer field7_0x70;
    pointer field8_0x78;
    pointer relink;
    pointer Load?;
    pointer field11_0x90;
    pointer field12_0x98;
    pointer field13_0xa0;
    pointer field14_0xa8;
    pointer field15_0xb0;
    pointer field16_0xb8;
    pointer field17_0xc0;
    pointer RecursiveFindMoid;
    pointer field19_0xd0;
    pointer field20_0xd8;
    pointer field21_0xe0;
    pointer field22_0xe8;
    pointer field23_0xf0;
    pointer field24_0xf8;
    pointer field25_0x100;
    pointer field26_0x108;
    pointer field27_0x110;
    pointer field28_0x118;
    pointer field29_0x120;
    pointer field30_0x128;
    pointer field31_0x130;
    pointer field32_0x138;
    pointer field33_0x140;
    pointer field34_0x148;
    pointer field35_0x150;
    pointer GetDisplayName;
};

struct BodyVFTABLE { /* Body's vtable: Node's 44 slots (0x000-0x15F) followed by Body's own 44 slots (0x160-0x2BF), 88 slots in all. The 88th slot was missing: 0x140352a30+0x2B8 holds the code pointer 0x14004EAA0 (Body_RestoreStage, the slot-87 function documented there) and only at +0x2C0 does the table end, where ASCII strings replace the code pointers. */
    struct NodeVFTABLE nodeVfTable;
    pointer field1_0x160;
    pointer field2_0x168;
    pointer field3_0x170;
    pointer field4_0x178;
    pointer field5_0x180;
    pointer field6_0x188;
    pointer field7_0x190;
    pointer field8_0x198;
    pointer field9_0x1a0;
    pointer field10_0x1a8;
    pointer field11_0x1b0;
    pointer field12_0x1b8;
    pointer field13_0x1c0;
    pointer field14_0x1c8;
    pointer field15_0x1d0;
    pointer field16_0x1d8;
    pointer field17_0x1e0;
    pointer field18_0x1e8;
    pointer field19_0x1f0;
    pointer field20_0x1f8;
    pointer field21_0x200;
    pointer field22_0x208;
    pointer field23_0x210;
    pointer field24_0x218;
    pointer field25_0x220;
    pointer field26_0x228;
    pointer field27_0x230;
    pointer field28_0x238;
    pointer field29_0x240;
    pointer field30_0x248;
    pointer field31_0x250;
    pointer field32_0x258;
    pointer field33_0x260;
    pointer field34_0x268;
    pointer field35_0x270;
    pointer field36_0x278;
    pointer field37_0x280;
    pointer field38_0x288;
    pointer field39_0x290;
    pointer field40_0x298;
    pointer field41_0x2a0;
    pointer field42_0x2a8;
    pointer field43_0x2b0;
    pointer field44_0x2b8;
};

typedef struct b2CircleShape b2CircleShape, *Pb2CircleShape;

struct b2CircleShape { /* Box2D circle shape: the b2Shape base plus a local centre. Length 0x18 is the per-type size b2Fixture_Destroy 0x140320cb0 hands to b2BlockAllocator_Free when the shape's type tag is 0 (0x18 circle / 0x38 edge / 0xa0 polygon / 0x30 chain), which is the only size evidence this subclass has: unlike the polygon and the edge there is no Clone or constructor for it in the binary (the game's only fixture creation path, Body_CreateFixture 0x14004b530, builds a polygon shape), so its vtable is unknown and its members are derived from b2CollideCircles 0x140330f30 and the base layout. */
    struct b2Shape base; /* vtable at +0, m_type = e_circle (0) at +8, radius at +0xc (b2CollideCircles sums the two shapes' +0xc values and transforms their +0x10 points). */
    struct Vec2 m_p; /* Local centre. b2CollideCircles 0x140330f30 transforms A->m_p read as +0x10 (x) and +0x14 (y) by the transform's rotation and position, and does the same for B->m_p. Together with the 0x18 free size this fixes m_p as the only member after the base. */
};

typedef struct b2FixtureDef b2FixtureDef, *Pb2FixtureDef;

struct b2FixtureDef { /* b2FixtureDef: the caller-filled fixture description that b2Fixture_Create copies into a fixture. Length 0x24 is a proven member extent, not an allocation size and therefore a LOWER BOUND: the type is only ever built on the stack (Body_CreateFixture 0x14004b530 keeps it in locals and passes its address to b2Body_CreateFixture), and its last member, the b2Filter at +0x1e, ends at +0x24. A C++ sizeof would round the same layout to 0x28. Every offset is double-checked by the two independent readers: the def-to-fixture copy in b2Fixture_Create 0x140320b30 reads +0x00/+0x08/+0x10/+0x14/+0x18/+0x1c/+0x1e/+0x22, and Body_CreateFixture writes exactly those slots in its local copy. */
    struct b2Shape *shape; /* Source shape, cloned into the fixture. b2Fixture_Create calls its vtable slot 1 (vtable+8) and never stores the pointer itself; Body_CreateFixture points it at its stack polygon. */
    void *userData; /* Copied verbatim to b2Fixture.m_userData (+0x40). Body_CreateFixture stores the owner Body here. */
    float friction; /* Copied to b2Fixture.m_friction (+0x20). Body_CreateFixture takes it from Body.friction (+0x1d4). */
    float restitution; /* Copied to b2Fixture.m_restitution (+0x24). Body_CreateFixture stores DAT_140354658 here. */
    float density; /* Copied to b2Fixture.m_density (+0). Body_CreateFixture computes it as Body_GetFixtureDensity(this) * 0.05. */
    bool isSensor; /* Single byte copied to b2Fixture.m_isSensor (+0x3a). Body_CreateFixture stores 0, i.e. Highfleet never makes a part fixture a sensor. */
    undefined field6_0x1d[1]; /* Alignment byte between the 1-byte isSensor at +0x1c and the 2-byte-aligned b2Filter at +0x1e; Body_CreateFixture's local def leaves it untouched (its isSensor slot is the byte at +0x1c, its filter dword starts at +0x1e). */
    struct b2Filter filter; /* Copied to b2Fixture.m_filter (+0x34) as a dword plus a word. Body_CreateFixture stores the default 0xffff0001 / 0. */
};

typedef struct b2PolygonShape b2PolygonShape, *Pb2PolygonShape;

struct b2PolygonShape { /* Box2D convex polygon shape, up to 8 vertices, with precomputed edge normals (the 2.4 layout). Length 0xa0 is exact, from two sites: b2PolygonShape_Clone 0x140318a00 allocates 0xa0 through b2BlockAllocator_Alloc, and b2Fixture_Destroy 0x140320cb0 passes 0xa0 to b2BlockAllocator_Free for a type-2 shape. Members: b2Shape base, local centroid, 8 vertex slots (0x18..0x58), 8 normal slots (0x58..0x98), the vertex count at 0x98, and 4 unused bytes to the 0xa0 size. The 8-vertex cap is what makes the normals land on 0x58, matching both the writers (b2PolygonShape_Set) and the readers (TestPoint / RayCast / ComputeMass), and it equals Body_CreateFixture's clamp of the mesh vertex count. */
    struct b2Shape base; /* vtable at +0, m_type = e_polygon (2) at +8, m_radius at +0xc. b2PolygonShape_Clone and Body_CreateFixture 0x14004b65x build the same prefix (vtable 0x1403529d8, type 2, radius DAT_14035466c). */
    struct Vec2 m_centroid; /* Local centroid. b2PolygonShape_Set 0x140319ba7 stores b2PolygonShape_ComputeCentroid's return there with MOVSD [RBX+0x10]; b2PolygonShape_Clone copies source+0x10 to dest+0x10 and Body_CreateFixture zeroes it before Set runs. */
    struct Vec2 m_vertices[8]; /* 8 vertex slots, 0x18..0x58. b2PolygonShape_Set copies the caller's array here 8 bytes at a time starting at +0x18; ComputeAABB, TestPoint, RayCast and ComputeMass walk it as 0x18+8*i; b2PolygonShape_Clone copies 0x18..0x98 as 16 qwords. */
    struct Vec2 m_normals[8]; /* 8 precomputed edge normals, 0x58..0x98. b2PolygonShape_Set writes normal i at 0x58+8*i (the store pair at shape+0x58/+0x5c in its loop); TestPoint reads 0x58/0x5c alongside the vertex at 0x18/0x1c; RayCast reads 0x58+8*i for the face normal of the hit edge. This array is the reason the polygon is 0xa0 and not 0x60. */
    int m_count; /* Vertex count (max 8). b2PolygonShape_Set writes its count argument to +0x98 first; every loop in ComputeAABB, ComputeMass, TestPoint and RayCast compares against [shape+0x98]; b2PolygonShape_Clone copies it; b2Fixture_Destroy frees 0xa0 for this type. */
    undefined field5_0x9c[4]; /* Trailing 4 bytes of the 0xa0 block: Clone copies only up to 0x9b and no other access to 0x9c..0xa0 was found, so no member is claimed. */
};

typedef struct b2TimeStep b2TimeStep, *Pb2TimeStep;

struct b2TimeStep { /* Per-sub-step time description passed to b2World_Solve (0x14031ada0) and b2World_SolveTOI (0x14031b130). Length 0x18: the last field is the bool at +0x14, padded to the 4-byte alignment of the struct's members (12 bytes of floats + 2 int32 + 1 bool = 0x15). It is built only on b2World_Step's stack and consumed only through the b2TimeStep* parameters, so the field set comes from Step's writes plus b2Island_Solve's reads. */
    float dt; /* Step stores its dt argument here (local_68); b2Island_Solve reads *step as the integration step h. */
    float inv_dt; /* 1/dt, computed in Step as FLOAT_1403524d8/dt (0 for dt<=0) and forwarded to the contact solver. */
    float dtRatio; /* dt * previous world m_inv_dt0, i.e. this step's length relative to the previous one. */
    int velocityIterations; /* int32 velocity iteration count (Step's third argument); b2Island_Solve bounds its velocity loop by step[3]. */
    int positionIterations; /* int32 position iteration count (Step's fourth argument); b2Island_Solve bounds its position loop by step[4]. */
    bool warmStarting; /* byte copy of b2World.m_warmStarting; b2Island_Solve tests it (*(char*)(step+5)) to decide whether to warm-start the contact solver. */
    undefined _pad_0x15[3]; /* Tail padding to the struct's natural 4-byte alignment. */
};

typedef struct Captain Captain, *PCaptain;

struct Captain { /* Highfleet 1.163 Captain - the ship captain record embedded in Creature (+0x19D0) and referenced by ObjectProperty<Captain>. 80 bytes (0x50), bounded from both sides: Captain_ConstructorDefault 0x14005c730 initializes ISerializable (0x48) and then writes dwords at +0x48 and +0x4C, while the next serialized Creature member (m_moral) starts at +0x1A20. Only the extent and the base are proven here - the two trailing dwords are unnamed. */
    struct ISerializable base; /* Inherited prefix: Captain_ConstructorDefault 0x14005c730 calls ISerializable::ISerializable, installs PTR_LAB_140354bf8, sets classname "Captain" and class code 0x4000000000000. */
    int field1_0x48; /* Initialized to 0 by Captain_ConstructorDefault 0x14005c730 and copied by copyOverCreature 0x14005f430. Meaning unknown. */
    int field2_0x4c; /* Initialized to 1 by Captain_ConstructorDefault 0x14005c730 and copied by copyOverCreature 0x14005f430. Meaning unknown. */
};

typedef struct CVec<CVec<VectorString56>> CVec<CVec<VectorString56>>, *PCVec<CVec<VectorString56>>;

typedef struct CVec<VectorString56> CVec<VectorString56>, *PCVec<VectorString56>;

typedef struct VectorString56 VectorString56, *PVectorString56;

struct VectorString56 { /* One 0x38-byte record of the VectorString56_* family: an MSVC SSO string (EscadraName) at +0, then 0x18 bytes of payload that the container operations copy verbatim. Stride 0x38 is proven twice: VectorString56_MoveRange 0x140014ea0 advances the source/destination by 7 qwords, and the same type's range destructor 0x140011780 (VectorString56_DestroyRange) advances by 7 qwords, frees the string buffer when maxLength (+0x18) > 0xf and resets the string to the empty SSO state (length=0, maxLength=0xf, buffer[0]=0). The payload at +0x20..+0x34 is copied as five dwords by MoveRange and is never interpreted by any helper seen; the record constructor is the ICF-mislabelled rep_140016ff0_* function called from VectorString56_PushBack 0x140014f90 with (dest, EscadraName*, dword) plus extra arguments. Name is descriptive (promoted from the existing VectorString56_* function family), not a recovered source name. */
    struct EscadraName name; /* 32-byte MSVC SSO string: buffer@0 (16 bytes), length@+0x10, maxLength@+0x18. Proven by VectorString56_DestroyRange 0x140011780 (frees *name only when maxLength > 0xf, then sets length=0, maxLength=0xf, buffer[0]=0) and by VectorString56_MoveRange 0x140014ea0, which steals the three string words and leaves the source with maxLength=0xf. */
    undefined field1_0x20[20]; /* 0x14 payload bytes: five dwords copied verbatim at +0x20/+0x24/+0x28/+0x2c/+0x30 by VectorString56_MoveRange. No reader identified, so neither the element widths nor the meaning are claimed; the record constructor's extra arguments land here. */
    undefined field2_0x34[4]; /* Trailing 4 bytes: not copied by VectorString56_MoveRange, consistent with an 8-byte alignment after the 32-byte string (0x34 content, 0x38 stride). */
};

struct CVec<VectorString56> { /* 24-byte native vector header (begin, end, capacityEnd) whose elements are 56-byte VectorString56 records stored inline. This is the element type of the Vector24_* family: Vector24_InsertReallocate 0x1400118a0 zero-initialises the new slot as three qwords (0x1400119f2/0x1400119f6/0x1400119fb), move-copies elements as three qwords leaving the source zeroed (0x140011a2b..0x140011a48), and destroys displaced elements through VectorString56_DestroyVector 0x1400173e0 (call at 0x140011a98), whose body frees a 0x38-stride array. Confirmed at call sites: Body_SpawnFireEffect 0x14001a3b0 alternates Vector24_InsertReallocate(&vec, ...) with VectorString56_InsertReallocate(element, ..., "thrust_01"/"thrust_02"/"thrust_03"). Because the element destructor is a fixed direct call inside Vector24_InsertReallocate, every one of its call sites is this instantiation; no other instantiation can fold onto it. */
    struct VectorString56 *begin; /* first inline VectorString56 of the owned allocation (stride 0x38) */
    struct VectorString56 *end; /* one past the last constructed record; (end - begin) / 0x38 is the count */
    struct VectorString56 *capacityEnd; /* one past the allocated capacity; freed by VectorString56_DestroyVector 0x1400173e0 (over-aligned blocks release their stored base pointer at -8) */
};

struct CVec<CVec<VectorString56>> { /* 24-byte vector header of 24-byte CVec<VectorString56> headers (a vector of vectors). Proven inside Vector24_InsertReallocate 0x1400118a0: the index is (pos - begin)/0x18 (0x1400118ba..0x1400118d6), the free-size math multiplies the count by 0x18 (0x140011acb..0x140011ad3), and each displaced element is the CVec<VectorString56> destroyed by 0x1400173e0. Vector24_PushBackZero 0x140014f30 writes three zero qwords at end and calls the same insert. Created so Vector24_InsertReallocate/Vector24_PushBackZero can stop being void *. */
    struct CVec<VectorString56> *begin; /* first inline element header (stride 0x18) */
    struct CVec<VectorString56> *end; /* one past the last constructed element header */
    struct CVec<VectorString56> *capacityEnd; /* one past the allocated capacity */
};

typedef struct CVec<EscadraName> CVec<EscadraName>, *PCVec<EscadraName>;

struct CVec<EscadraName> { /* Native three-pointer vector header (24 bytes) with 0x20-byte EscadraName (EscadraString) elements, i.e. the game's CVec<EscadraString>. Proven on Profile.m_schedule/m_objectives: vsProperty_ReadField 0x1401907e0 copy-constructs one EscadraName through CopyEscadraName into end and then advances end by 0x20. */
    struct EscadraName *begin; /* first element slot of the owned allocation; the allocation is freed by the vector, the pointed-to objects are not owned */
    struct EscadraName *end; /* one past the last initialized element; the element count is (end - begin) / element size */
    struct EscadraName *capacity_end; /* one past the allocated capacity; reallocation grows through the game's own vector helpers */
};

typedef struct CVec<GUI> CVec<GUI>, *PCVec<GUI>;

typedef struct GUI GUI, *PGUI;

struct CVec<GUI> { /* 24-byte native vector header (begin, end, capacityEnd) of GUI pointers, same three-pointer shape as CVec<Link>/CVec<ISerializable>. Proven by Gui_FindElements 0x1401a9210, which writes the triple {+0, +8, +0x10} it is handed: appended elements are stored 8 bytes wide (`*end = element; end += 8`) and the grow path calls the vector helper at 0x140005e10 with the same triple. Two further consumers build the identical local triple and free [begin, capacityEnd) themselves: Gui_DestroyElementsByName 0x1401a9420 and Gui_DestroyElementsWithPrefix 0x140242920. Elements are GUI objects, not nodes: each is dereferenced through its own vtable (slot +0x48 called on every collected element) and its name string sits at +0xa40. */
    struct GUI *begin; /* first element slot; freed with free() after the over-alignment guard in Gui_DestroyElementsByName/Gui_DestroyElementsWithPrefix */
    struct GUI *end; /* advanced by 8 for every match appended by Gui_FindElements 0x1401a9210 */
    struct GUI *capacityEnd; /* compared with end to trigger the reallocating append; the 33 existing CVec<...> types use this spelling, CVec<Vec2>/CVec<EscadraName>/CVec<int> use capacity_end */
};

struct GUI { /* Highfleet 1.163 GUI (Body-derived widget). 3696 bytes (0xE70): CopyObject 0x1401bfd00 allocates New(0xe70) for class tag 0x4000f and runs GUI::GUI_1 0x14012a620; initializeGuiProperties 0x14015fa60 writes ISerializable.code = 0x4000f at this+0x28. Size corroborated by the derived class Slider: CopyObject allocates New(0xea8) for class tag 0x14000f = GUI + 0x38. Layout seeded from logdot/highfleet-rs v1_163/gui.rs and verified registration-by-registration against the 56 property registrations in initializeGuiProperties and the raw default stores in GUI_2 0x14012a910. */
    struct Body base; /* Inherited prefix: the non-virtual Body base (2624 = 0xA40) occupies offset zero. GUI_2 0x14012a910 and GUI_1 0x14012a620 run Body::Body_Constructor 0x140015ed0 (which runs Node::Node and installs BodyVFTABLE 0x140352a30) and then overwrite *this with GuiVFTABLE (type /_GUI/GUIVFTABLE, 848 bytes = 106 slots). Gui's own members therefore start at 0xA40 (plan rule 2: parent members are not re-listed). */
    struct EscadraName guid; /* Serialized as m_guid (SProperty registration at 0x14015fe8b; target LEA R14,[RDI+0xA40] @0x14015fbce is stored into the property at +0x30). Reference layout names this member identifier. Registered only when the ISerializable flag byte at this+0x40 is set: CMP byte ptr [RDI+0x40],BL @0x14015fe7f skips all 56 registrations when it is zero. Both constructors leave it empty (length 0, maxLength 0xF, buffer[0] 0). */
    struct EscadraName valueStr; /* Serialized as m_value_str (SProperty @0x14015ff21; target LEA R12,[RDI+0xA60] @0x14015fbee). Empty by default (@0x14015fc02). */
    float value; /* Serialized as m_value (FProperty @0x14016007f binds this+0xA80). Zeroed by GUI_2 and by the qword store MOV qword [RDI+0xA80],RBX @0x14015fc07. */
    float min; /* Serialized as m_min (FProperty @0x14015ffba binds this+0xA84). */
    float max; /* Serialized as m_max (FProperty @0x140160020 binds this+0xA88). Zeroed with the qword store at 0xA80. */
    int fontcolor; /* Serialized as m_fontcolor through the signed integer codec (IProperty @0x1401600de binds this+0xA8C). Default 0xFFFFFFFF (MOV dword [RDI+0xA8C],0xFFFFFFFF @0x14015fabb). Reference layout calls it text_color and reads packed colour bits; the codec is signed, so int. */
    float borderWidth; /* Serialized as m_border_width (FProperty @0x140160141 binds this+0xA90). Default 8.0f (@0x14015fac5). */
    float borderWidthText; /* Serialized as m_border_width_text (FProperty @0x1401601ae binds this+0xA94). Default 8.0f (@0x14015facf). */
    struct EscadraName unknown_0a98h; /* Type proven, meaning unknown. EscadraString: both constructors SSO-initialise it (length at param_1[0x155], maxLength 0xF at [0x156], buffer[0] at 0xA98) and initializeGuiProperties copies "" into it (LEA RCX,[RDI+0xA98] @0x14015fad9). No property registration binds this offset, so it is not serialized. */
    struct EscadraName backname; /* Serialized as m_backname (SProperty @0x14016020d; target LEA R13,[RDI+0xAB8] @0x14015faef). Default "gui_std" (len 7) @0x14015fb06. */
    struct EscadraName backnameFocus; /* Serialized as m_backname_focus (SProperty @0x14016029a; target LEA R15,[RDI+0xAD8] @0x14015fb0b). Default "gui_std_focus" (len 13). */
    struct EscadraName backnameUse; /* Serialized as m_backname_use (SProperty @0x14016032d) and *also* as m_backname_checked (SProperty @0x1401603b2): both registrations store the same target, LEA RSI,[RDI+0xAF8] @0x14015fb27, so the game serializes this one string under both keys. Default "gui_std_click" (len 13) @0x14015fb22. */
    struct EscadraName backnameChecked; /* hypothesis: the storage that m_backname_checked was meant to bind. EscadraString is proven - initializeGuiProperties copies "gui_std_click" (len 13) into it (LEA RCX,[RDI+0xB18] @0x14015fb3e) and both constructors SSO-initialise it (param_1[0x165]/[0x166]) - but no property registration binds 0xB18. */
    struct EscadraName forename; /* Serialized as m_forename (SProperty @0x140160437 binds this+0xB38). Empty by default (@0x14015fb6d). */
    struct EscadraName bagetname; /* Serialized as m_bagetname (SProperty @0x1401604c2 binds this+0xB58). Empty by default (@0x14015fb83). */
    void *mediaHandle; /* Cached media handle for this element; not serialized. Only non-zero writer: Gui_ResolveMediaName 0x14016bc70 stores the result of rep_140164780_CopyNameIntoMedia_(Media_res, name) with MOV qword ptr [RDI+0xB78],RAX @0x14016bcfa after comparing the request with the cached EscadraName at +0xA98 (len +0xAA8, cap +0xAB0). Cleared by initializeGuiProperties 0x14015fa60 (@0x14015fb8a) and by resetGuiStrings 0x14015cc30 (@0x14015cc39). No reader was found in the ~3,000 decompiled functions searched, and neither the GUI destructor nor its copy constructor touches it, so the consumer and any ownership are unproven: the value is only assigned and cleared. 0xB80..0xBB0 (four 1.0f at 0xB80/0xB84/0xB88/0xB8C, four zeroed qwords at 0xB90/0xB98/0xBA0/0xBA8) stays undefined. */
    undefined field17_0xb80[48];
    int action; /* Serialized as m_action (IProperty @0x14016054d binds this+0xBB0). Zeroed @0x14015fc14. */
    undefined field19_0xbb4[4]; /* Never written by GUI_2 0x14012a910 or initializeGuiProperties 0x14015fa60. Alignment padding between the 4-byte action at 0xBB0 and the 8-aligned Link at 0xBB8. */
    struct Link guiL1; /* m_gui_l1 serializes Link.id at this+0xBC8 (LProperty, LEA RBX,[RDI+0xBC8] @0x1401605cf, address stored as the property target). initializeGuiProperties installs it with SetLink 0x140194de0 (LEA RCX,[RDI+0xBB8] @0x14015fc1a) and GUI_2 writes LinkVFTABLE. */
    struct Link guiL2; /* m_gui_l2 serializes Link.id at this+0xBE0 (LProperty @0x14016061c, LEA RBX,[RDI+0xBE0] @0x14016062d). SetLink @0x14015fc28. */
    struct Link guiL3; /* m_gui_l3 serializes Link.id at this+0xBF8 (LProperty @0x14016067a). SetLink @0x14015fc36. */
    int guiI1; /* Serialized as m_gui_i1 (IProperty @0x1401606d8). Zeroed with the qword store at 0xC00 (@0x14015fc44). */
    int guiI2; /* Serialized as m_gui_i2 (IProperty @0x140160734). */
    int guiI3; /* Serialized as m_gui_i3 (IProperty @0x140160790). */
    undefined field26_0xc0c[4]; /* Covered only by the adjacent qword store at 0xC08 (MOV qword [RDI+0xC08],RBX @0x14015fc4b); no independent access. Padding before the 8-aligned EscadraString at 0xC10. */
    struct EscadraName guiS1; /* Serialized as m_gui_s1 (SProperty @0x1401607ec binds this+0xC10). Empty by default. */
    struct EscadraName guiS2; /* Serialized as m_gui_s2 (SProperty @0x140160877 binds this+0xC30). */
    struct EscadraName guiS3; /* Serialized as m_gui_s3 (SProperty @0x140160902 binds this+0xC50). */
    double guiTimestamp; /* Serialized as m_gui_timestamp (DProperty @0x14016098d binds this+0xC70). Zeroed by the qword store at 0xC70 (@0x14015fc94). */
    undefined field31_0xc78;
    undefined field32_0xc79;
    undefined field33_0xc7a;
    undefined field34_0xc7b;
    byte opacityHalved;
    byte isChecked;
    undefined field37_0xc7e;
    undefined field38_0xc7f;
    struct CVec<ISerializable> checklist; /* Serialized as m_checklist through VProperty (base vtable 0x14035df28, bound at 0x140160ab6); 24-byte CVec triple at 0xC80/0xC88/0xC90. Object-pointer vector: VProperty::Serialize_ 0x1401912a0 walks it with an 8-byte stride and calls each element's vtable Serialize, and GUI::Relink 0x140165f70 counts (end - begin) >> 3 and calls [element vtable + 0x40] on every element, logging 'ERR: Gui::relink failed with m_checklist #%i.' */
    byte isEditing;
    undefined field41_0xc99;
    undefined field42_0xc9a;
    undefined field43_0xc9b;
    int textedMax; /* Serialized as m_texted_max (IProperty @0x140161111 binds this+0xC9C). Zeroed @0x14015fd5c. */
    byte clickable; /* Serialized as m_clickable (BProperty @0x1401609f5; raw flag byte, never bool). Defaults to 1: MOV dword [RDI+0xCA0],0x1 @0x14015fca2 also clears the three flags below. */
    byte checkable; /* Serialized as m_checkable (BProperty @0x140160a59). Default 0. */
    byte textable; /* Serialized as m_textable (BProperty @0x140160b17). Default 0. */
    byte dropable; /* Serialized as m_dropable (BProperty @0x140160b74). Default 0. */
    byte interactiveOpacity; /* Serialized as m_interactive_opacity through a BProperty bound to this+0xca4. Registered by Panel_AddProperty 0x140165b80, which is Panel's slot-7 override and registers Panel's own m_backname_hat at 0xe70 alongside this inherited GUI byte. Raw flag byte, not bool; the following 3 bytes are alignment. */
    undefined3 field50_0xca5;
    struct EscadraName text; /* Serialized as m_text (SProperty @0x140160bd1 binds this+0xCA8). Empty by default. */
    struct EscadraName unknown_0cc8h; /* Type proven, meaning unknown: both constructors SSO-initialise it (param_1[0x19B]/[0x19C]) and initializeGuiProperties copies "" into it (@0x14015fcdf). No property binds 0xCC8. */
    struct EscadraName note; /* Serialized as m_note (SProperty @0x140160c63 binds this+0xCE8). */
    struct EscadraName str; /* Serialized as m_str (SProperty @0x140160cf5 binds this+0xD08). Reference layout uses the same name. */
    undefined field55_0xd28[80]; /* Bulk-zeroed native state: GUI_2 zeroes the nine qwords 0xD28..0xD68 (param_1[0x1A5]..[0x1AD]) and initializeGuiProperties the qwords at 0xD70/0xD78/0xD80 (@0x14015fd10..@0x14015fd1e). No property binds any of it. */
    int textCounter; /* Serialized as m_text_counter (IProperty @0x140161058 binds this+0xD78). Zeroed by the qword store at 0xD78 (@0x14015fd17). */
    undefined field57_0xd7c[12]; /* Covered only by the qword stores at 0xD78 and 0xD80 (@0x14015fd17, @0x14015fd1e); no independent access. Padding before the EscadraString at 0xD88. */
    struct EscadraName fontname; /* Serialized as m_fontname (SProperty @0x140160d87 binds this+0xD88). Default "flash_large_shadow" (len 0x12) @0x14015fd37. Reference layout names this member font. */
    float fontScale; /* Serialized as m_fontscale (FProperty @0x140160e19 binds this+0xDA8). Default 1.0f (@0x14015fd3c). */
    int fontBlend; /* Serialized as m_fontblend (IProperty @0x140160e86 binds this+0xDAC). Default 2, written by the qword store at 0xDAC (@0x14015fd46) which also clears 0xDB0. */
    float textGlitchTimer;
    int align; /* Serialized as m_align (IProperty @0x140160ee2 binds this+0xDB4). Native integer, not an inferred enum; default 2, written by the qword store at 0xDB4 (@0x14015fd51) which also clears m_centered. */
    int centered; /* Serialized as m_centered (IProperty @0x140160f3e binds this+0xDB8). Native integer, not a flag byte; default 0 (@0x14015fd51). */
    float textShiftX; /* Serialized as m_text_shift.x (FProperty @0x140160f9a; LEA RCX,[RDI+0xDBC] @0x140160fcd). Zeroed by the qword store at 0xDBC (@0x14015fd62). */
    float textShiftY; /* Serialized as m_text_shift.y (FProperty @0x140160ff9; LEA RBX,[RDI+0xDC0] @0x14016100a). */
    undefined field66_0xdc4[12]; /* First part of the reference hole unknown_0dc4h. 0xDC8 is a 4-byte value taken from an external text-style template (template lookup + MOV dword [RDI+0xDC8],ECX @0x14015fd96), and GUI_2 zeroes that dword; 0xDC4 and 0xDCC are never written. */
    struct EscadraName unknown_0dd0h; /* Type proven, meaning unknown: initializeGuiProperties fills this EscadraString from the same text-style template (stringCopyWithMemoryFree 0x140017d90, LEA RCX,[RDI+0xDD0] @0x14015fda0) and both constructors SSO-initialise it (param_1[0x1BC]/[0x1BD]). No property binds it. Inside the reference hole unknown_0dc4h. */
    undefined field68_0xdf0[20]; /* Template remainder: MOV dword [RDI+0xDF0],EAX @0x14015fdaf (template +0x28), qword zero at 0xDF8, dword zero at 0xE00. Closes the reference hole unknown_0dc4h (0xDC4..0xE04). */
    byte rotateText; /* Serialized as rotateText - the only registration whose key has no m_ prefix (BProperty @0x1401610b4 binds this+0xE04). Zeroed by MOV word [RDI+0xE04],BX @0x14015fe5b, which also clears 0xE05. */
    undefined field70_0xe05[3]; /* Cleared only by the 16-bit store at 0xE04; no independent access. Padding before the 4-byte m_alarm at 0xE08. */
    float alarm; /* Serialized as m_alarm (FProperty @0x14016116d binds this+0xE08). Zeroed with the qword store at 0xE08 (@0x14015fdfc). */
    float alarmPosX; /* Serialized as m_alarm_pos.x (FProperty @0x1401611cc binds this+0xE0C). */
    float alarmPosY; /* Serialized as m_alarm_pos.y (FProperty @0x14016122b binds this+0xE10). Zeroed @0x14015fe03. */
    undefined field74_0xe14[4]; /* Never written by either function (the qword store at 0xE0C covers 0xE0C..0xE14 only). Padding before the EscadraString at 0xE18. */
    struct EscadraName alarmSpriteName; /* Type proven, meaning unknown: both constructors SSO-initialise it (param_1[0x1C3]/[0x1C5]/[0x1C6]) and initializeGuiProperties copies "" into it (@0x14015fe1a). No property binds it. The reference layout treats 0xE14..0xE38 as unknown_0e14h. */
    byte alarmBacksound; /* Serialized as m_alarm_backsound (BProperty @0x140161348 binds this+0xE38). Default 0 (@0x14015fe1f). */
    undefined field77_0xe39[3]; /* Never written by either function; padding before m_alarm_volume at 0xE3C. */
    float alarmVolume; /* Serialized as m_alarm_volume (FProperty @0x1401612e9 binds this+0xE3C). Default 20.0f (@0x14015fe2f). */
    float alarmSpeed; /* Serialized as m_alarm_speed (FProperty @0x14016128a binds this+0xE40). Default 1.0f (@0x14015fe25). */
    undefined field80_0xe44;
    undefined field81_0xe45;
    undefined field82_0xe46;
    undefined field83_0xe47;
    void *alarmAnimation;
    uint alarmColor;
    undefined field86_0xe54;
    undefined field87_0xe55;
    undefined field88_0xe56;
    undefined field89_0xe57;
    undefined field90_0xe58;
    undefined field91_0xe59;
    undefined field92_0xe5a;
    undefined field93_0xe5b;
    undefined field94_0xe5c;
    undefined field95_0xe5d;
    undefined field96_0xe5e;
    undefined field97_0xe5f;
    undefined field98_0xe60;
    undefined field99_0xe61;
    undefined field100_0xe62;
    undefined field101_0xe63;
    undefined field102_0xe64;
    undefined field103_0xe65;
    undefined field104_0xe66;
    undefined field105_0xe67;
    undefined field106_0xe68;
    undefined field107_0xe69;
    undefined field108_0xe6a;
    undefined field109_0xe6b;
    undefined field110_0xe6c;
    undefined field111_0xe6d;
    undefined field112_0xe6e;
    undefined field113_0xe6f;
};

typedef struct CVec<InstanceRecord@ShaderBackground> CVec<InstanceRecord@ShaderBackground>, *PCVec<InstanceRecord@ShaderBackground>;

typedef struct InstanceRecord@ShaderBackground InstanceRecord@ShaderBackground, *PInstanceRecord@ShaderBackground;

struct CVec<InstanceRecord@ShaderBackground> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderBackground's per-instance vertex records. Element size 0x24, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderBackground). */
    struct InstanceRecord@ShaderBackground *begin;
    struct InstanceRecord@ShaderBackground *end;
    struct InstanceRecord@ShaderBackground *capacityEnd;
};

struct InstanceRecord@ShaderBackground { /* Per-instance vertex record of ShaderBackground, element of its 24-byte CVec at +0x100. Element size 0x24 measured twice: ShaderBackground_EmitVerticesA 0x140089970 and ShaderBackground_EmitVerticesB 0x140089a80 index the vector's begin pointer with `cursor * 0x24`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

typedef struct CVec<InstanceRecord@ShaderBloom> CVec<InstanceRecord@ShaderBloom>, *PCVec<InstanceRecord@ShaderBloom>;

typedef struct InstanceRecord@ShaderBloom InstanceRecord@ShaderBloom, *PInstanceRecord@ShaderBloom;

struct CVec<InstanceRecord@ShaderBloom> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderBloom's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderBloom). */
    struct InstanceRecord@ShaderBloom *begin;
    struct InstanceRecord@ShaderBloom *end;
    struct InstanceRecord@ShaderBloom *capacityEnd;
};

struct InstanceRecord@ShaderBloom { /* Per-instance vertex record of ShaderBloom, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderBloom_EmitVerticesA 0x14008a360 and ShaderBloom_EmitVerticesB 0x14008a590 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

typedef struct CVec<InstanceRecord@ShaderBlur> CVec<InstanceRecord@ShaderBlur>, *PCVec<InstanceRecord@ShaderBlur>;

typedef struct InstanceRecord@ShaderBlur InstanceRecord@ShaderBlur, *PInstanceRecord@ShaderBlur;

struct InstanceRecord@ShaderBlur { /* Per-instance vertex record of ShaderBlur, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderBlur_EmitVerticesA 0x14008aa70 and ShaderBlur_EmitVerticesB 0x14008aca0 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

struct CVec<InstanceRecord@ShaderBlur> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderBlur's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderBlur). */
    struct InstanceRecord@ShaderBlur *begin;
    struct InstanceRecord@ShaderBlur *end;
    struct InstanceRecord@ShaderBlur *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderClouds> CVec<InstanceRecord@ShaderClouds>, *PCVec<InstanceRecord@ShaderClouds>;

typedef struct InstanceRecord@ShaderClouds InstanceRecord@ShaderClouds, *PInstanceRecord@ShaderClouds;

struct InstanceRecord@ShaderClouds { /* Per-instance vertex record of ShaderClouds, element of its 24-byte CVec at +0x100. Element size 0x2c measured twice: ShaderClouds_EmitVerticesA 0x14008b630 and ShaderClouds_EmitVerticesB 0x14008b820 index the vector's begin pointer with `cursor * 0x2c`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

struct CVec<InstanceRecord@ShaderClouds> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderClouds's per-instance vertex records. Element size 0x2c, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderClouds). */
    struct InstanceRecord@ShaderClouds *begin;
    struct InstanceRecord@ShaderClouds *end;
    struct InstanceRecord@ShaderClouds *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderColor> CVec<InstanceRecord@ShaderColor>, *PCVec<InstanceRecord@ShaderColor>;

typedef struct InstanceRecord@ShaderColor InstanceRecord@ShaderColor, *PInstanceRecord@ShaderColor;

struct InstanceRecord@ShaderColor { /* Per-instance vertex record of ShaderColor, element of its 24-byte CVec at +0x100. Element size 0x18 measured twice: ShaderColor_EmitVerticesA 0x14008bfa0 and ShaderColor_EmitVerticesB 0x14008c300 index the vector's begin pointer with `cursor * 0x18`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
};

struct CVec<InstanceRecord@ShaderColor> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderColor's per-instance vertex records. Element size 0x18, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderColor). */
    struct InstanceRecord@ShaderColor *begin;
    struct InstanceRecord@ShaderColor *end;
    struct InstanceRecord@ShaderColor *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderDefault> CVec<InstanceRecord@ShaderDefault>, *PCVec<InstanceRecord@ShaderDefault>;

typedef struct InstanceRecord@ShaderDefault InstanceRecord@ShaderDefault, *PInstanceRecord@ShaderDefault;

struct CVec<InstanceRecord@ShaderDefault> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDefault's per-instance vertex records. Element size 0x28, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDefault). */
    struct InstanceRecord@ShaderDefault *begin;
    struct InstanceRecord@ShaderDefault *end;
    struct InstanceRecord@ShaderDefault *capacityEnd;
};

struct InstanceRecord@ShaderDefault { /* Per-instance vertex record of ShaderDefault, element of its 24-byte CVec at +0x100. Element size 0x28 measured twice: ShaderDefault_EmitVerticesA 0x14008ce70 and ShaderDefault_EmitVerticesB 0x14008d070 index the vector's begin pointer with `cursor * 0x28`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

typedef struct CVec<InstanceRecord@ShaderDeferringClose> CVec<InstanceRecord@ShaderDeferringClose>, *PCVec<InstanceRecord@ShaderDeferringClose>;

typedef struct InstanceRecord@ShaderDeferringClose InstanceRecord@ShaderDeferringClose, *PInstanceRecord@ShaderDeferringClose;

struct CVec<InstanceRecord@ShaderDeferringClose> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDeferringClose's per-instance vertex records. Element size 0x34, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDeferringClose). */
    struct InstanceRecord@ShaderDeferringClose *begin;
    struct InstanceRecord@ShaderDeferringClose *end;
    struct InstanceRecord@ShaderDeferringClose *capacityEnd;
};

struct InstanceRecord@ShaderDeferringClose { /* Per-instance vertex record of ShaderDeferringClose, element of its 24-byte CVec at +0x100. Element size 0x34 measured twice: ShaderDeferringClose_EmitVerticesA 0x14008d880 and ShaderDeferringClose_EmitVerticesB 0x14008da50 index the vector's begin pointer with `cursor * 0x34`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float f7;
    float f8;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

typedef struct CVec<InstanceRecord@ShaderDeferringCloseAndPrebloom> CVec<InstanceRecord@ShaderDeferringCloseAndPrebloom>, *PCVec<InstanceRecord@ShaderDeferringCloseAndPrebloom>;

typedef struct InstanceRecord@ShaderDeferringCloseAndPrebloom InstanceRecord@ShaderDeferringCloseAndPrebloom, *PInstanceRecord@ShaderDeferringCloseAndPrebloom;

struct CVec<InstanceRecord@ShaderDeferringCloseAndPrebloom> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDeferringCloseAndPrebloom's per-instance vertex records. Element size 0x50, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDeferringCloseAndPrebloom). */
    struct InstanceRecord@ShaderDeferringCloseAndPrebloom *begin;
    struct InstanceRecord@ShaderDeferringCloseAndPrebloom *end;
    struct InstanceRecord@ShaderDeferringCloseAndPrebloom *capacityEnd;
};

struct InstanceRecord@ShaderDeferringCloseAndPrebloom { /* Per-instance vertex record of ShaderDeferringCloseAndPrebloom, element of its 24-byte CVec at +0x100. Element size 0x50 measured twice: ShaderDeferringCloseAndPrebloom_EmitVerticesA 0x14008ee80 and ShaderDeferringCloseAndPrebloom_EmitVerticesB 0x14008f570 index the vector's begin pointer with `cursor * 0x50`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float f7;
    float f8;
    float f9;
    float f10;
    float f11;
    float f12;
    float f13;
    float f14;
    undefined field15_0x3c[4]; /* no emitter store touches 0x3c..0x40 */
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

typedef struct CVec<InstanceRecord@ShaderDeferringFar> CVec<InstanceRecord@ShaderDeferringFar>, *PCVec<InstanceRecord@ShaderDeferringFar>;

typedef struct InstanceRecord@ShaderDeferringFar InstanceRecord@ShaderDeferringFar, *PInstanceRecord@ShaderDeferringFar;

struct CVec<InstanceRecord@ShaderDeferringFar> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDeferringFar's per-instance vertex records. Element size 0x34, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDeferringFar). */
    struct InstanceRecord@ShaderDeferringFar *begin;
    struct InstanceRecord@ShaderDeferringFar *end;
    struct InstanceRecord@ShaderDeferringFar *capacityEnd;
};

struct InstanceRecord@ShaderDeferringFar { /* Per-instance vertex record of ShaderDeferringFar, element of its 24-byte CVec at +0x100. Element size 0x34 measured twice: ShaderDeferringFar_EmitVerticesA 0x14008fe60 and ShaderDeferringFar_EmitVerticesB 0x140090040 index the vector's begin pointer with `cursor * 0x34`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float f7;
    float f8;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

typedef struct CVec<InstanceRecord@ShaderDeferringFarPrerendered> CVec<InstanceRecord@ShaderDeferringFarPrerendered>, *PCVec<InstanceRecord@ShaderDeferringFarPrerendered>;

typedef struct InstanceRecord@ShaderDeferringFarPrerendered InstanceRecord@ShaderDeferringFarPrerendered, *PInstanceRecord@ShaderDeferringFarPrerendered;

struct CVec<InstanceRecord@ShaderDeferringFarPrerendered> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDeferringFarPrerendered's per-instance vertex records. Element size 0x18, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDeferringFarPrerendered). */
    struct InstanceRecord@ShaderDeferringFarPrerendered *begin;
    struct InstanceRecord@ShaderDeferringFarPrerendered *end;
    struct InstanceRecord@ShaderDeferringFarPrerendered *capacityEnd;
};

struct InstanceRecord@ShaderDeferringFarPrerendered { /* Per-instance vertex record of ShaderDeferringFarPrerendered, element of its 24-byte CVec at +0x100. Element size 0x18 measured twice: ShaderDeferringFarPrerendered_EmitVerticesA 0x140090b60 and ShaderDeferringFarPrerendered_EmitVerticesB 0x140090de0 index the vector's begin pointer with `cursor * 0x18`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
};

typedef struct CVec<InstanceRecord@ShaderDeferringFarStepness> CVec<InstanceRecord@ShaderDeferringFarStepness>, *PCVec<InstanceRecord@ShaderDeferringFarStepness>;

typedef struct InstanceRecord@ShaderDeferringFarStepness InstanceRecord@ShaderDeferringFarStepness, *PInstanceRecord@ShaderDeferringFarStepness;

struct InstanceRecord@ShaderDeferringFarStepness { /* Per-instance vertex record of ShaderDeferringFarStepness, element of its 24-byte CVec at +0x100. Element size 0x38 measured twice: ShaderDeferringFarStepness_EmitVerticesA 0x140091530 and ShaderDeferringFarStepness_EmitVerticesB 0x140091740 index the vector's begin pointer with `cursor * 0x38`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float f7;
    float f8;
    undefined field9_0x24[4]; /* no emitter store touches 0x24..0x28 */
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

struct CVec<InstanceRecord@ShaderDeferringFarStepness> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDeferringFarStepness's per-instance vertex records. Element size 0x38, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDeferringFarStepness). */
    struct InstanceRecord@ShaderDeferringFarStepness *begin;
    struct InstanceRecord@ShaderDeferringFarStepness *end;
    struct InstanceRecord@ShaderDeferringFarStepness *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderDeferringMid> CVec<InstanceRecord@ShaderDeferringMid>, *PCVec<InstanceRecord@ShaderDeferringMid>;

typedef struct InstanceRecord@ShaderDeferringMid InstanceRecord@ShaderDeferringMid, *PInstanceRecord@ShaderDeferringMid;

struct InstanceRecord@ShaderDeferringMid { /* Per-instance vertex record of ShaderDeferringMid, element of its 24-byte CVec at +0x100. Element size 0x4c measured twice: ShaderDeferringMid_EmitVerticesA 0x140091d90 and ShaderDeferringMid_EmitVerticesB 0x140092010 index the vector's begin pointer with `cursor * 0x4c`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float f7;
    float f8;
    float f9;
    undefined field10_0x28[4]; /* no emitter store touches 0x28..0x2c */
    float f10;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
    float f11;
    float f12;
    float f13;
};

struct CVec<InstanceRecord@ShaderDeferringMid> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDeferringMid's per-instance vertex records. Element size 0x4c, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDeferringMid). */
    struct InstanceRecord@ShaderDeferringMid *begin;
    struct InstanceRecord@ShaderDeferringMid *end;
    struct InstanceRecord@ShaderDeferringMid *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderDeferringSubscreen> CVec<InstanceRecord@ShaderDeferringSubscreen>, *PCVec<InstanceRecord@ShaderDeferringSubscreen>;

typedef struct InstanceRecord@ShaderDeferringSubscreen InstanceRecord@ShaderDeferringSubscreen, *PInstanceRecord@ShaderDeferringSubscreen;

struct InstanceRecord@ShaderDeferringSubscreen { /* Per-instance vertex record of ShaderDeferringSubscreen, element of its 24-byte CVec at +0x100. Element size 0x24 measured twice: ShaderDeferringSubscreen_EmitVerticesA 0x140092580 and ShaderDeferringSubscreen_EmitVerticesB 0x1400926a0 index the vector's begin pointer with `cursor * 0x24`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

struct CVec<InstanceRecord@ShaderDeferringSubscreen> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDeferringSubscreen's per-instance vertex records. Element size 0x24, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDeferringSubscreen). */
    struct InstanceRecord@ShaderDeferringSubscreen *begin;
    struct InstanceRecord@ShaderDeferringSubscreen *end;
    struct InstanceRecord@ShaderDeferringSubscreen *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderDepth> CVec<InstanceRecord@ShaderDepth>, *PCVec<InstanceRecord@ShaderDepth>;

typedef struct InstanceRecord@ShaderDepth InstanceRecord@ShaderDepth, *PInstanceRecord@ShaderDepth;

struct CVec<InstanceRecord@ShaderDepth> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDepth's per-instance vertex records. Element size 0x28, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDepth). */
    struct InstanceRecord@ShaderDepth *begin;
    struct InstanceRecord@ShaderDepth *end;
    struct InstanceRecord@ShaderDepth *capacityEnd;
};

struct InstanceRecord@ShaderDepth { /* Per-instance vertex record of ShaderDepth, element of its 24-byte CVec at +0x100. Element size 0x28 measured twice: ShaderDepth_EmitVerticesA 0x140092a80 and ShaderDepth_EmitVerticesB 0x140092c30 index the vector's begin pointer with `cursor * 0x28`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

typedef struct CVec<InstanceRecord@ShaderDithering> CVec<InstanceRecord@ShaderDithering>, *PCVec<InstanceRecord@ShaderDithering>;

typedef struct InstanceRecord@ShaderDithering InstanceRecord@ShaderDithering, *PInstanceRecord@ShaderDithering;

struct InstanceRecord@ShaderDithering { /* Per-instance vertex record of ShaderDithering, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderDithering_EmitVerticesA 0x1400937b0 and ShaderDithering_EmitVerticesB 0x1400939e0 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

struct CVec<InstanceRecord@ShaderDithering> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderDithering's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderDithering). */
    struct InstanceRecord@ShaderDithering *begin;
    struct InstanceRecord@ShaderDithering *end;
    struct InstanceRecord@ShaderDithering *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderGlitch> CVec<InstanceRecord@ShaderGlitch>, *PCVec<InstanceRecord@ShaderGlitch>;

typedef struct InstanceRecord@ShaderGlitch InstanceRecord@ShaderGlitch, *PInstanceRecord@ShaderGlitch;

struct CVec<InstanceRecord@ShaderGlitch> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderGlitch's per-instance vertex records. Element size 0x3c, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderGlitch). */
    struct InstanceRecord@ShaderGlitch *begin;
    struct InstanceRecord@ShaderGlitch *end;
    struct InstanceRecord@ShaderGlitch *capacityEnd;
};

struct InstanceRecord@ShaderGlitch { /* Per-instance vertex record of ShaderGlitch, element of its 24-byte CVec at +0x100. Element size 0x3c measured twice: ShaderGlitch_EmitVerticesA 0x1400947a0 and ShaderGlitch_EmitVerticesB 0x140094960 index the vector's begin pointer with `cursor * 0x3c`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    undefined field6_0x18[20]; /* no emitter store touches 0x18..0x2c */
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

typedef struct CVec<InstanceRecord@ShaderLighting> CVec<InstanceRecord@ShaderLighting>, *PCVec<InstanceRecord@ShaderLighting>;

typedef struct InstanceRecord@ShaderLighting InstanceRecord@ShaderLighting, *PInstanceRecord@ShaderLighting;

struct CVec<InstanceRecord@ShaderLighting> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderLighting's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderLighting). */
    struct InstanceRecord@ShaderLighting *begin;
    struct InstanceRecord@ShaderLighting *end;
    struct InstanceRecord@ShaderLighting *capacityEnd;
};

struct InstanceRecord@ShaderLighting { /* Per-instance vertex record of ShaderLighting, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderLighting_EmitVerticesA 0x140094ff0 and ShaderLighting_EmitVerticesB 0x140095220 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

typedef struct CVec<InstanceRecord@ShaderLightingMap> CVec<InstanceRecord@ShaderLightingMap>, *PCVec<InstanceRecord@ShaderLightingMap>;

typedef struct InstanceRecord@ShaderLightingMap InstanceRecord@ShaderLightingMap, *PInstanceRecord@ShaderLightingMap;

struct CVec<InstanceRecord@ShaderLightingMap> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderLightingMap's per-instance vertex records. Element size 0x54, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderLightingMap). */
    struct InstanceRecord@ShaderLightingMap *begin;
    struct InstanceRecord@ShaderLightingMap *end;
    struct InstanceRecord@ShaderLightingMap *capacityEnd;
};

struct InstanceRecord@ShaderLightingMap { /* Per-instance vertex record of ShaderLightingMap, element of its 24-byte CVec at +0x100. Element size 0x54 measured twice: ShaderLightingMap_EmitVerticesA 0x140095b10 and ShaderLightingMap_EmitVerticesB 0x140095dc0 index the vector's begin pointer with `cursor * 0x54`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float f7;
    float f8;
    float f9;
    float f10;
    float f11;
    float f12;
    float f13;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
    undefined field15_0x48[4]; /* no emitter store touches 0x48..0x4c */
    float f14;
    float f15;
};

typedef struct CVec<InstanceRecord@ShaderMapPostProcessing> CVec<InstanceRecord@ShaderMapPostProcessing>, *PCVec<InstanceRecord@ShaderMapPostProcessing>;

typedef struct InstanceRecord@ShaderMapPostProcessing InstanceRecord@ShaderMapPostProcessing, *PInstanceRecord@ShaderMapPostProcessing;

struct CVec<InstanceRecord@ShaderMapPostProcessing> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderMapPostProcessing's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderMapPostProcessing). */
    struct InstanceRecord@ShaderMapPostProcessing *begin;
    struct InstanceRecord@ShaderMapPostProcessing *end;
    struct InstanceRecord@ShaderMapPostProcessing *capacityEnd;
};

struct InstanceRecord@ShaderMapPostProcessing { /* Per-instance vertex record of ShaderMapPostProcessing, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderMapPostProcessing_EmitVerticesA 0x140094ff0 and ShaderMapPostProcessing_EmitVerticesB 0x140095220 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

typedef struct CVec<InstanceRecord@ShaderOutline> CVec<InstanceRecord@ShaderOutline>, *PCVec<InstanceRecord@ShaderOutline>;

typedef struct InstanceRecord@ShaderOutline InstanceRecord@ShaderOutline, *PInstanceRecord@ShaderOutline;

struct CVec<InstanceRecord@ShaderOutline> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderOutline's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderOutline). */
    struct InstanceRecord@ShaderOutline *begin;
    struct InstanceRecord@ShaderOutline *end;
    struct InstanceRecord@ShaderOutline *capacityEnd;
};

struct InstanceRecord@ShaderOutline { /* Per-instance vertex record of ShaderOutline, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderOutline_EmitVerticesA 0x1400969d0 and ShaderOutline_EmitVerticesB 0x140096c40 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

typedef struct CVec<InstanceRecord@ShaderPost> CVec<InstanceRecord@ShaderPost>, *PCVec<InstanceRecord@ShaderPost>;

typedef struct InstanceRecord@ShaderPost InstanceRecord@ShaderPost, *PInstanceRecord@ShaderPost;

struct CVec<InstanceRecord@ShaderPost> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderPost's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderPost). */
    struct InstanceRecord@ShaderPost *begin;
    struct InstanceRecord@ShaderPost *end;
    struct InstanceRecord@ShaderPost *capacityEnd;
};

struct InstanceRecord@ShaderPost { /* Per-instance vertex record of ShaderPost, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderPost_EmitVerticesA 0x1400937b0 and ShaderPost_EmitVerticesB 0x1400939e0 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

typedef struct CVec<InstanceRecord@ShaderPrebloom> CVec<InstanceRecord@ShaderPrebloom>, *PCVec<InstanceRecord@ShaderPrebloom>;

typedef struct InstanceRecord@ShaderPrebloom InstanceRecord@ShaderPrebloom, *PInstanceRecord@ShaderPrebloom;

struct InstanceRecord@ShaderPrebloom { /* Per-instance vertex record of ShaderPrebloom, element of its 24-byte CVec at +0x100. Element size 0x4c measured twice: ShaderPrebloom_EmitVerticesA 0x1400976e0 and ShaderPrebloom_EmitVerticesB 0x140097950 index the vector's begin pointer with `cursor * 0x4c`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    undefined field6_0x18[36]; /* no emitter store touches 0x18..0x3c */
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

struct CVec<InstanceRecord@ShaderPrebloom> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderPrebloom's per-instance vertex records. Element size 0x4c, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderPrebloom). */
    struct InstanceRecord@ShaderPrebloom *begin;
    struct InstanceRecord@ShaderPrebloom *end;
    struct InstanceRecord@ShaderPrebloom *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderPrebloomAndOutline> CVec<InstanceRecord@ShaderPrebloomAndOutline>, *PCVec<InstanceRecord@ShaderPrebloomAndOutline>;

typedef struct InstanceRecord@ShaderPrebloomAndOutline InstanceRecord@ShaderPrebloomAndOutline, *PInstanceRecord@ShaderPrebloomAndOutline;

struct InstanceRecord@ShaderPrebloomAndOutline { /* Per-instance vertex record of ShaderPrebloomAndOutline, element of its 24-byte CVec at +0x100. Element size 0x40 measured twice: ShaderPrebloomAndOutline_EmitVerticesA 0x1400985c0 and ShaderPrebloomAndOutline_EmitVerticesB 0x140098970 index the vector's begin pointer with `cursor * 0x40`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    undefined field7_0x1c[20]; /* no emitter store touches 0x1c..0x30 */
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

struct CVec<InstanceRecord@ShaderPrebloomAndOutline> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderPrebloomAndOutline's per-instance vertex records. Element size 0x40, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderPrebloomAndOutline). */
    struct InstanceRecord@ShaderPrebloomAndOutline *begin;
    struct InstanceRecord@ShaderPrebloomAndOutline *end;
    struct InstanceRecord@ShaderPrebloomAndOutline *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderPrebloomAndOutlineLOD> CVec<InstanceRecord@ShaderPrebloomAndOutlineLOD>, *PCVec<InstanceRecord@ShaderPrebloomAndOutlineLOD>;

typedef struct InstanceRecord@ShaderPrebloomAndOutlineLOD InstanceRecord@ShaderPrebloomAndOutlineLOD, *PInstanceRecord@ShaderPrebloomAndOutlineLOD;

struct InstanceRecord@ShaderPrebloomAndOutlineLOD { /* Per-instance vertex record of ShaderPrebloomAndOutlineLOD, element of its 24-byte CVec at +0x100. Element size 0x40 measured twice: ShaderPrebloomAndOutlineLOD_EmitVerticesA 0x1400995c0 and ShaderPrebloomAndOutlineLOD_EmitVerticesB 0x140099970 index the vector's begin pointer with `cursor * 0x40`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    undefined field7_0x1c[20]; /* no emitter store touches 0x1c..0x30 */
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

struct CVec<InstanceRecord@ShaderPrebloomAndOutlineLOD> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderPrebloomAndOutlineLOD's per-instance vertex records. Element size 0x40, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderPrebloomAndOutlineLOD). */
    struct InstanceRecord@ShaderPrebloomAndOutlineLOD *begin;
    struct InstanceRecord@ShaderPrebloomAndOutlineLOD *end;
    struct InstanceRecord@ShaderPrebloomAndOutlineLOD *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderRadialBlur> CVec<InstanceRecord@ShaderRadialBlur>, *PCVec<InstanceRecord@ShaderRadialBlur>;

typedef struct InstanceRecord@ShaderRadialBlur InstanceRecord@ShaderRadialBlur, *PInstanceRecord@ShaderRadialBlur;

struct InstanceRecord@ShaderRadialBlur { /* Per-instance vertex record of ShaderRadialBlur, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderRadialBlur_EmitVerticesA 0x14008aa70 and ShaderRadialBlur_EmitVerticesB 0x14008aca0 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

struct CVec<InstanceRecord@ShaderRadialBlur> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderRadialBlur's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderRadialBlur). */
    struct InstanceRecord@ShaderRadialBlur *begin;
    struct InstanceRecord@ShaderRadialBlur *end;
    struct InstanceRecord@ShaderRadialBlur *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderRainDrops> CVec<InstanceRecord@ShaderRainDrops>, *PCVec<InstanceRecord@ShaderRainDrops>;

typedef struct InstanceRecord@ShaderRainDrops InstanceRecord@ShaderRainDrops, *PInstanceRecord@ShaderRainDrops;

struct InstanceRecord@ShaderRainDrops { /* Per-instance vertex record of ShaderRainDrops, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderRainDrops_EmitVerticesA 0x1400937b0 and ShaderRainDrops_EmitVerticesB 0x1400939e0 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

struct CVec<InstanceRecord@ShaderRainDrops> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderRainDrops's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderRainDrops). */
    struct InstanceRecord@ShaderRainDrops *begin;
    struct InstanceRecord@ShaderRainDrops *end;
    struct InstanceRecord@ShaderRainDrops *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderShadowMapping> CVec<InstanceRecord@ShaderShadowMapping>, *PCVec<InstanceRecord@ShaderShadowMapping>;

typedef struct InstanceRecord@ShaderShadowMapping InstanceRecord@ShaderShadowMapping, *PInstanceRecord@ShaderShadowMapping;

struct InstanceRecord@ShaderShadowMapping { /* Per-instance vertex record of ShaderShadowMapping, element of its 24-byte CVec at +0x100. Element size 0x2c measured twice: ShaderShadowMapping_EmitVerticesA 0x14009a970 and ShaderShadowMapping_EmitVerticesB 0x14009ab10 index the vector's begin pointer with `cursor * 0x2c`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
    float f5;
    float f6;
    float color[4]; /* packed ARGB of the source record expanded to RGBA floats by Color_ARGBToFloat4 at this offset */
};

struct CVec<InstanceRecord@ShaderShadowMapping> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderShadowMapping's per-instance vertex records. Element size 0x2c, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderShadowMapping). */
    struct InstanceRecord@ShaderShadowMapping *begin;
    struct InstanceRecord@ShaderShadowMapping *end;
    struct InstanceRecord@ShaderShadowMapping *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderShockwave> CVec<InstanceRecord@ShaderShockwave>, *PCVec<InstanceRecord@ShaderShockwave>;

typedef struct InstanceRecord@ShaderShockwave InstanceRecord@ShaderShockwave, *PInstanceRecord@ShaderShockwave;

struct InstanceRecord@ShaderShockwave { /* Per-instance vertex record of ShaderShockwave, element of its 24-byte CVec at +0x100. Element size 0x14 measured twice: ShaderShockwave_EmitVerticesA 0x1400937b0 and ShaderShockwave_EmitVerticesB 0x1400939e0 index the vector's begin pointer with `cursor * 0x14`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
    float f3;
    float f4;
};

struct CVec<InstanceRecord@ShaderShockwave> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderShockwave's per-instance vertex records. Element size 0x14, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderShockwave). */
    struct InstanceRecord@ShaderShockwave *begin;
    struct InstanceRecord@ShaderShockwave *end;
    struct InstanceRecord@ShaderShockwave *capacityEnd;
};

typedef struct CVec<InstanceRecord@ShaderShockwaveTemplate> CVec<InstanceRecord@ShaderShockwaveTemplate>, *PCVec<InstanceRecord@ShaderShockwaveTemplate>;

typedef struct InstanceRecord@ShaderShockwaveTemplate InstanceRecord@ShaderShockwaveTemplate, *PInstanceRecord@ShaderShockwaveTemplate;

struct CVec<InstanceRecord@ShaderShockwaveTemplate> { /* 24-byte std::vector triple (begin/end/capacityEnd) of ShaderShockwaveTemplate's per-instance vertex records. Element size 0xc, measured from the emitter index and the vector resize instantiation (see InstanceRecord@ShaderShockwaveTemplate). */
    struct InstanceRecord@ShaderShockwaveTemplate *begin;
    struct InstanceRecord@ShaderShockwaveTemplate *end;
    struct InstanceRecord@ShaderShockwaveTemplate *capacityEnd;
};

struct InstanceRecord@ShaderShockwaveTemplate { /* Per-instance vertex record of ShaderShockwaveTemplate, element of its 24-byte CVec at +0x100. Element size 0xc measured twice: ShaderShockwaveTemplate_EmitVerticesA 0x14009b630 and ShaderShockwaveTemplate_EmitVerticesB 0x14009b790 index the vector's begin pointer with `cursor * 0xc`, and every store below is a 32-bit write at that index. All fields are float: the stores are float expressions, or the float bit patterns 0.5f/1.0f/-1.0f, or Color_ARGBToFloat4 output. Names are positional (f0..fN in offset order) because the HLSL input names are not in the binary; `color` is named after its writer. */
    float f0;
    float f1;
    float f2;
};

typedef struct CVec<Link> CVec<Link>, *PCVec<Link>;

struct CVec<Link> { /* std::vector<Link> control block (24 bytes): begin, end, capacityEnd. Element stride is exactly sizeof(Link) = 24 because the Escadra vector destructor 0x1400052b0 advances with link + 1 over a Link and calls freeLinkMemory_ on every element before freeing [begin, capacityEnd). Split out from CVec<ISerializable>, whose elements are pointers, because Link elements are stored inline. */
    struct Link *begin; /* first inline Link of the owned allocation; elements are exactly 24 bytes because the destructor 0x1400052b0 advances with link + 1 over a Link and calls freeLinkMemory_ on each element. */
    struct Link *end; /* one past the last constructed Link. Escadra_CopyFrom 0x1400e5530 reallocs with (end - begin) / 0x18 as the element count. */
    struct Link *capacityEnd; /* one past the allocated capacity; the destructor frees [begin, capacityEnd) through the CRT operator delete. */
};

typedef struct CVec<Property> CVec<Property>, *PCVec<Property>;

struct CVec<Property> { /* 24-byte std::vector triple of Property pointers. Effect_BaseDestructor 0x1400871e0 walks effect+0x98..+0xa8 and calls Property_ClearOwnedVectors then free() on each element, so the element type is /_Property/Property. */
    struct Property *begin;
    struct Property *end;
    struct Property *capacityEnd;
};

typedef struct CVec<ShaderParamNew> CVec<ShaderParamNew>, *PCVec<ShaderParamNew>;

typedef struct ShaderParamNew ShaderParamNew, *PShaderParamNew;

struct ShaderParamNew {
    void *vfTable; /* Installed by the class constructor: 0x140359138; the base class has no constructor of its own - the three subclasses that derive from it directly write the same four members, which is what fixes this layout. Three slots (0x18 bytes: destructor, getter, committer); the eleven parameter vtables sit exactly 0x18 apart in .rdata, which is how the slot count is known. No <Class>VFTABLE composite exists for this family yet, and the toolkit cannot create function definitions for the slots, so the member stays void *. */
    void *owner; /* Owning Effect, 2nd argument of every ShaderParam*New constructor; the parameter notifies it when its value changes. */
    bool ownsValue; /* 1 when the constructor allocated the value block itself (ShaderParamFloatNew_Constructor 0x14009f960, ShaderParamVectorNew_Constructor 0x14009fab0 both do New()); 0 when the value is a constant-buffer field supplied by the caller (the *ConstructorBound variants 0x14009f9a0 / 0x14009faf0). */
    undefined field_0x11[7]; /* Padding between the owning flag and the value pointer; only the byte at 0x10 is ever written or read. */
    void *value; /* Pointer to the value: either the block the constructor allocated (unbound parameters) or the address inside a ConstantBuffer the wrapper handed in (bound parameters). For the texture parameters it is the ShaderResourceView the wrapper created. */
};

struct CVec<ShaderParamNew> { /* 24-byte std::vector triple of ShaderParamNew pointers. Effect_AddFloatParam 0x140087510, Effect_AddIntParam 0x140087690 and Effect_SetInstanceMatrices 0x140088460 all allocate a ShaderParam*New leaf (New(0x20)/New(0x28)) and push it into effect+0x80; Effect_BaseDestructor releases them through vtable slot 0. */
    struct ShaderParamNew *begin;
    struct ShaderParamNew *end;
    struct ShaderParamNew *capacityEnd;
};

typedef struct CVec<Technique> CVec<Technique>, *PCVec<Technique>;

typedef struct Technique Technique, *PTechnique;

typedef struct VShader VShader, *PVShader;

typedef struct PShader PShader, *PPShader;

typedef struct Shader Shader, *PShader;

typedef struct ShaderVFTABLE ShaderVFTABLE, *PShaderVFTABLE;

struct Shader {
    struct ShaderVFTABLE *vfTable; /* Vtable 0x140356af0 (.?AVShader@@); one slot, so the class contributes only a virtual destructor. No Shader_Constructor exists: both derived constructors install the base vtable themselves (0x140088be0, 0x140088c00). */
    void *device; /* Device wrapper stored by both derived constructors (0x140088be0 / 0x140088c00) and read at 0x140088d10 / 0x140089210. Size 16 is proven by PShader: New(0x18) at 0x14009f7e7 with its own only member at +0x10. */
};

struct CVec<Technique> {
    struct Technique *begin;
    struct Technique *end;
    struct Technique *capacityEnd;
};

struct PShader {
    struct Shader base; /* Parent proven by PShader_Destructor 0x140088c20, which resets vfTable to Shader's table 0x140356af0 before optionally freeing the object - the same chain VShader uses. RTTI .?AVPShader@@, type descriptor 0x1403c3a88; the class-hierarchy descriptor reports one base class. */
    void *pixelShader; /* ID3D11PixelShader: out-pointer of ID3D11Device::CreatePixelShader (device vtable +0x78) in PShader_CompileFromFile 0x140088d10, which loads &this+0x10 at 0x140088d66; released by PShader_Destructor. The class is New(0x18) at 0x14009f7c7, i.e. the 16-byte Shader base plus this qword. */
};

struct ShaderVFTABLE {
    pointer slot0; /* Single virtual slot: Shader_Destructor 0x140088c80. Vtable 0x140356af0, RTTI .?AVShader@@ (type descriptor 0x1403c3a48). Re-installed by 0x140088c80 / 0x140088c20 / 0x140088cb0, which is how PShader and VShader chain to this base. */
};

struct VShader {
    struct Shader base; /* Parent proven by 0x140088cb0, which installs VShader's vtable and then the Shader base vtable (0x140356af0); RTTI .?AVVShader@@ (type descriptor 0x1403c3a68) on 0x140356b00. */
    undefined field_0x10[32]; /* Neither 0x140088c00, 0x140089210 nor 0x140088cb0 touches 0x10..0x30, yet the allocation is New(0x40) at 0x14009c2b8: four uninitialised pointer-sized members whose meaning is unresolved. */
    void *vertexShader; /* Created by device vtable slot 0x60 (CreateVertexShader) into this slot in 0x140089210; released through vtable slot 0x10 in 0x140088cb0. */
    void *inputLayout; /* Created by device vtable slot 0x58 (CreateInputLayout) into this slot in 0x140089210 from the caller's input-element array. */
};

struct Technique { /* 0x48-byte vertex/pixel program pairing built on demand by Renderer_BuildTechnique 0x1400a0860 and owned by the Effect that asked for it (Effect.techniques). Plain record: no vtable, freed with free() after Technique_ClearLists. */
    void *renderer; /* Renderer that owns the compiled programs. Effect_BuildTechnique passes the effect's owner field straight through, and Renderer_BuildTechnique looks the two programs up in that renderer's cache at +0x2e0 (RbTreeStride104_ConstructNode) before allocating this record. Every reset call in Technique_ResetBindings 0x1400a07a0 goes through *(renderer+0x20), the immediate context. */
    struct VShader *vertexShader; /* Vertex program: the first cache hit, cast to .?AVVShader@@ (RTTI type descriptor 0x1403c3a58) in Renderer_BuildTechnique. Technique_ResetBindings unbinds the program's vertexShader (+0x30) and inputLayout (+0x38). */
    struct PShader *pixelShader; /* Pixel program: the second cache hit, cast to .?AVPShader@@ (RTTI type descriptor 0x1403c3a78). Technique_ResetBindings unbinds its pixelShader (+0x10). */
    undefined field3_0x18[24]; /* First of two 8-byte-stride pointer lists (begin/end/capacityEnd): zeroed by Renderer_BuildTechnique 0x1400a0860, counted as (end-begin)>>3 by Technique_ResetBindings, and freed by Technique_ClearLists 0x1400a0660. No writer in this build - Technique_AddRenderState 0x1400a0710 appends here only for mask bit 0 and neither caller passes it - so element type and purpose stay unproven. */
    undefined field4_0x30[24]; /* Second pointer list, the one in use: seeded by Renderer_BuildTechnique with its 6th argument and appended by Technique_AddRenderState(technique, state, 2) from ShaderDefault_Init 0x14008c9c0 and ShaderShockwave_Init 0x14009ae40. Elements are the render states List_FindOrAppendNode80 0x140083d70 returns from the renderer's descriptor-keyed cache (0x34-byte blend descriptor, object created through the renderer's vtable +0xb8). Those handles have no datatype, so the triple stays a hole. */
};

typedef struct CVec<undefined4> CVec<undefined4>, *PCVec<undefined4>;

struct CVec<undefined4> { /* Vector header whose element is an anonymous 4-byte blob: the stride-4 instantiations (int, float) fold into one address the same way. */
    undefined4 *begin;
    undefined4 *end;
    undefined4 *capacityEnd;
};

typedef struct CVec<undefined8> CVec<undefined8>, *PCVec<undefined8>;

struct CVec<undefined8> { /* Vector header whose element is an anonymous 8-byte blob. Used where one ICF-folded address serves every pointer-sized instantiation: the element meaning differs per caller, the width does not. */
    undefined8 *begin;
    undefined8 *end;
    undefined8 *capacityEnd;
};

typedef struct CVec<Vec2> CVec<Vec2>, *PCVec<Vec2>;

struct CVec<Vec2> { /* std::vector<Vec2> header (three pointers), the Vec2 instantiation of the CVec<T> family that already holds CVec<float>, CVec<int>, CVec<Link>, CVec<EscadraName> and CVec<ISerializable>. Used for Intel_polygon's vertex list, where the 8-byte element stride is proven by the VectorStride8 inserts and by Intel_RecomputeCentroid 0x1400ec290 reading consecutive floats. */
    struct Vec2 *begin; /* First vertex. */
    struct Vec2 *end; /* One past the last vertex. */
    struct Vec2 *capacity_end; /* End of the allocation. */
};

typedef struct HashMap HashMap, *PHashMap;

typedef struct HashMapCell HashMapCell, *PHashMapCell;

typedef struct HashMapBucket HashMapBucket, *PHashMapBucket;

struct HashMapBucket { /* One bucket of a HashMap: the two cell pointers bounding that bucket's run inside the map's list. Stride is proved by every bucket access in the binary: the entry is read as buckets + (hash & mask)*0x10 and its second pointer as buckets + 8 + (hash & mask)*0x10 (HashMap_FindStringKey 0x1400586d0, CreateTriggerVal 0x14005c0b0, 0x1400a1170, HashMap_FindU64Key 0x1401a26f0). The default 8-bucket array is 16 eight-byte slots filled with the sentinel by Vector_Resize8(&map+0x18, 0x10, head) at 0x14028889c / 0x1402897b6, i.e. two slots per bucket. */
    struct HashMapCell *first; /* first cell of this bucket's run, or the map's sentinel when the bucket is empty. Insert rewrites it when the bucket's first cell is the insertion point (bucket[idx].first = newCell). */
    struct HashMapCell *last; /* last cell of this bucket's run (or the sentinel). Find starts here and walks prev; insert rewrites it when the cell the new one follows was the bucket's last (bucket[idx].last = newCell). */
};

struct HashMap { /* 64-byte MSVC _Hash header as compiled in this binary: maxLoadFactor@0x00 (float), circular list sentinel@0x08, size@0x10, bucket vector@0x18 (begin/end/capacity; 16 bytes per bucket = two cell pointers), mask@0x30, bucketCount@0x38. The header carries no key or value type: the same layout is used by string-keyed maps (cells 0x38 with a float value, 0x50 with an EscadraName value) and by u64-keyed maps (cells 0x58; HashMap_FindU64Key 0x1401a26f0 reads mask@0x30, buckets@0x18 and head@0x08 exactly like this one). Constructed by 0x140288840 for trigger/unlocks/events and inlined at 0x140289761 for strigger. */
    float maxLoadFactor; /* cached load factor, 1.0f in every constructed map (MOV dword [RBX],0x3f800000 at 0x1402897a9; *param_1 = 0x3f800000 in 0x140288840). Insert rehashes when (size+1) / bucketCount exceeds it. */
    undefined field1_0x4[4]; /* padding: the constructor writes only 4 bytes at +0. */
    struct HashMapCell *head; /* sentinel cell of the circular list, self-linked while the map is empty: New(0x38) at 0x14028884b for trigger/unlocks/events, New(0x50) at 0x140289777 for strigger. Find compares a bucket's last cell against it to detect an empty bucket, and insert links the first element before it. */
    ulonglong size; /* element count: insert stores *(longlong *)(map+0x10) = size + 1 and refuses growth past 0x492492492492492 (2^64/0x38, MSVC max_size for 0x38-byte cells) with std::_Xlength_error("unordered_map/set too long"). */
    struct HashMapBucket *buckets; /* begin of the owned bucket array; index = hash & mask and empty slots hold the sentinel. Filled for the default 8 buckets by Vector_Resize8(map+0x18, 0x10, head) at 0x14028889c (trigger/unlocks/events) and 0x1402897b6 (strigger). */
    struct HashMapBucket *bucketsEnd; /* one past the last used bucket. Written only inside the 8-byte vector resize helper 0x1400e82d0, which stores param_1[1] = begin + count; no inline hash code reads it, the rehash path consumes the triple. */
    struct HashMapBucket *bucketsCapacity; /* one past the allocated buckets; the same helper stores param_1[2] = begin + count for the fresh allocation. */
    ulonglong mask; /* bucket index mask = bucketCount - 1 (constructed as 7 next to 8 at 0x140289799/0x1402897a1). Every lookup forms the index as hash & mask, so the role is exact rather than inferred. */
    ulonglong bucketCount; /* bucket count = mask + 1 (8 at construction). The load-factor test divides by this field, so it is not a size bound: insert computes (float)(size+1) / (float)*(map+0x38) and compares against maxLoadFactor. */
};

struct HashMapCell { /* Link prefix shared by every cell of a HashMap:  next/prev of the circular list owned by the header's sentinel. The sentinel allocated by the container constructor (New(0x38) at 0x14028884b, New(0x50) at 0x140289777) is this same prefix, and keys start at 0x10 in every string-keyed instantiation, so a 16-byte base reproduces the shared part without fixing a value type. */
    struct HashMapCell *next; /* next cell in the map's circular list; the sentinel at map+0x08 is a cell whose next/prev point at the first/last cell. Insert links a new cell with *(cell)=after; *(after+8)=cell and walks chains forward through this pointer. */
    struct HashMapCell *prev; /* previous cell; the find helper 0x1400586d0 walks a bucket backwards through it (local_38 = local_38[1]) and insert 0x14005c0b0 seeks the insertion point the same way. */
};

typedef struct HashMapCell<EscadraName,EscadraName> HashMapCell<EscadraName,EscadraName>, *PHashMapCell<EscadraName,EscadraName>;

struct HashMapCell<EscadraName,EscadraName> { /* Cell of unordered_map<EscadraName, EscadraName> as compiled here: link prefix, key at 0x10, 0x20-byte EscadraName value at 0x30, no padding. Size proved twice: New(0x50) in HashMap_InsertStringPairKey 0x14018efa0 and New(0x50) at 0x140289777 for the inline Profile.strigger constructor, with the 0x333333333333333 (2^64/80) length_error limit in the same insert agreeing. Only Profile.strigger (0x470) uses it; the mssProperty codec 0x140190fa0/0x140190340 moves and serializes a full EscadraName at cell+0x30 (length cell+0x40, SSO maxLength cell+0x48). */
    struct HashMapCell link; /* next/prev of the owning map's circular list. */
    struct EscadraName key; /* key string; same layout and same find comparison as the float-valued cell. */
    struct EscadraName value; /* inline 32-byte string value, not a pointer: mssProperty_WriteField 0x140190fa0 writes cell+0x30 with length at cell+0x40 and the SSO check on cell+0x48, i.e. one whole EscadraName. */
};

typedef struct HashMapCell<EscadraName,float> HashMapCell<EscadraName,float>, *PHashMapCell<EscadraName,float>;

struct HashMapCell<EscadraName,float> { /* Cell of unordered_map<EscadraName, float> as compiled here: 16-byte link prefix, 0x20-byte EscadraName key at 0x10, 4-byte float value at 0x30, 4 bytes of tail padding. Size proved twice: New(0x38) in CreateTriggerVal 0x14005c0b0 and in 0x1400a1170, and the length_error limit 0x492492492492492 = 2^64/56 beside the size field. Used by Profile.trigger (0x3F0), Profile.unlocks (0x430) and Profile.events (0x4B0); the msfProperty codec 0x140190ea0/0x140190170 reads and writes the value as float. */
    struct HashMapCell link; /* next/prev of the owning map's circular list. */
    struct EscadraName key; /* key string, same offsets as /auto_structs/EscadraName (buffer@cell+0x10, length@cell+0x20, maxLength@cell+0x28). Insert moves the source string in and empties the source (length=0, maxLength=0xf); find compares length@0x20 and memcmp's buffer@0x10. */
    float value; /* 4-byte value slot. msfProperty_WriteField 0x140190ea0 serializes it as 'name|float' (std::basic_ostream::operator<<(*(float *)(cell+0x30))); Profile_UnlockShip 0x1402a8ed0 compares it with 0.0 and stores 0x3f800000; Profile_GetDiscontentEventName 0x1400ba0f0 tests it against 0.0. */
    undefined field3_0x34[4]; /* tail padding to the 8-byte cell alignment (0x38 total). */
};

typedef struct HashMapInsertResult HashMapInsertResult, *PHashMapInsertResult;

struct HashMapInsertResult { /* Out-parameter of every outlined HashMap insert, i.e. MSVC pair<iterator,bool>: the cell and whether it was created. CreateTriggerVal 0x14005c0b0 writes *(result)=cell and *(result+8)=0/1 and returns result; the find helper 0x1400586d0 writes the same 16-byte shape as {position, found-or-null}. Length 16 is the caller-reserved size: every call site passes a 16-byte stack slot (e.g. MOV R8,RDX; LEA RDX,[RSP+0x20] with SUB RSP,0x38 at 0x1400a1bb0), while the insert itself writes 9 bytes. */
    struct HashMapCell *cell; /* the existing or freshly linked cell. Callers add 0x30 to reach the value slot: CreateTriggerBlank 0x1400a1bb0 is MOV RAX,[RAX]; ADD RAX,0x30; RET. */
    byte inserted; /* 1 on the create path, 0 when the key already existed. No caller in this binary was observed reading it. */
    undefined field2_0x9[7]; /* padding to the 16-byte pair size; never written. */
};

typedef struct SentinelList<Intel_polygon> SentinelList<Intel_polygon>, *PSentinelList<Intel_polygon>;

typedef struct DLL<Intel_polygon> DLL<Intel_polygon>, *PDLL<Intel_polygon>;

typedef struct Intel_polygon Intel_polygon, *PIntel_polygon;

struct SentinelList<Intel_polygon> { /* Intrusive list header {head sentinel cell, count} holding Intel_polygon elements, the polygon counterpart of SentinelList<Item> / SentinelList<ISerializable> with a fatter cell. Proven by Intel's own list at +0xc8: Intel_InitBaseFields 0x1400f7db0 self-links a New(0x40) sentinel into +0xc8 and zeroes the count at +0xd0, IntelPolygonList_AppendCopy 0x1400fde10 raises the count and inserts before the sentinel, Intel_CopyAssign 0x1400e5b30 and Intel_RecomputeCentroid 0x1400ec290 walk it, and Intel_Destructor 0x1400e5040 destroys it. */
    struct DLL<Intel_polygon> *head; /* Sentinel cell of the circular list; Intel_InitBaseFields 0x1400f7db0 allocates it with New(0x40) and sets next = prev = self. */
    ulonglong count; /* Element count; incremented by IntelPolygonList_AppendCopy 0x1400fde10 right after the node is linked and decremented by Intel_Destructor 0x1400e5040 while destroying the cells. */
};

struct Intel_polygon { /* Highfleet 1.163 Intel polygon record (.?AVIntel_polygon@@), 48 bytes (0x30). Size and shape from the only allocation site, IntelPolygonList_AppendCopy 0x1400fde10: New(0x40) list cell whose payload starts at cell+0x10, and IntelPolygon_Destructor 0x1400e5220 treats that payload as {vptr, qword, int, vertex vector} ending at 0x30. The vtable slot 0 (installed into every cell at cell+0x10) is PTR_IntelPolygon_ScalarDeletingDestructor_14035dfe8 = 0x1400e7dc0. No base class: IntelPolygon_Destructor never chains a base destructor. */
    undefined field0_0x0[8]; /* vfTable. Every copy path stores PTR_IntelPolygon_ScalarDeletingDestructor_14035dfe8 (IntelPolygonList_AppendCopy 0x1400fde10, Intel_CopyAssign 0x1400e5b30, Escadra_AddIntelEntry 0x1400eb460); IntelPolygon_Destructor 0x1400e5220 reinstalls it. The table has no named composite, and a vptr-only 'IObject' base is not nested (the same exception ratified for Effect), so the slot stays raw. */
    undefined field1_0x8[8]; /* Opaque qword copied verbatim by every copy path (Intel_CopyAssign 0x1400e5b30 copies it into the new cell, Escadra_AddIntelEntry 0x1400eb460 compares it as the merge identity of an existing polygon). Never arithmetic'd, so a Vec2 or timestamp reading cannot be distinguished - left raw. */
    int field2_0x10; /* Dword zeroed at cell creation and copied verbatim on every merge/copy; no reader found. hypothesis: a polygon kind/mode discriminator. */
    undefined field3_0x14[4]; /* Alignment before the vertex vector; no code touches it. */
    struct CVec<Vec2> vertices; /* Vertex list. 8-byte Vec2 elements: Intel_RecomputeCentroid 0x1400ec290 walks begin..end and adds each element's x (+0) and y (+4), and IntelPolygonList_AppendCopy 0x1400fde10 / Intel_CopyAssign 0x1400e5b30 copy the elements through VectorStride8_InsertValue with 8-byte stride stores. Released by IntelPolygon_Destructor 0x1400e5220 (begin/end/capacity_end). */
};

struct DLL<Intel_polygon> { /* One cell of Intel's polygon sentinel list: the DLL bookkeeping pair plus the Intel_polygon payload INLINE, which is why the cell is 0x40 instead of the 0x18-0x20 of the pointer-payload DLL<T> variants. Cells are New(0x40) in IntelPolygonList_AppendCopy 0x1400fde10, Intel_CopyAssign 0x1400e5b30 and Escadra_AddIntelEntry 0x1400eb460; next/prev are self-linked for the sentinel and the payload vtable is stored at cell+0x10 in all three. */
    struct DLL<Intel_polygon> *next; /* Circular next pointer; the sentinel cell points at itself when the list is empty. */
    struct DLL<Intel_polygon> *prev; /* Circular previous pointer. */
    struct Intel_polygon object; /* Polygon payload stored by value (payload vptr at cell+0x10). Unlike DLL<ISerializable>, whose 'data' is a pointer, this list inlines its element, so the cell is 0x10 + 0x30 = 0x40. */
};

typedef struct SentinelList<ISerializable> SentinelList<ISerializable>, *PSentinelList<ISerializable>;

typedef struct DLL<ISerializable> DLL<ISerializable>, *PDLL<ISerializable>;

struct SentinelList<ISerializable> { /* Non-owning circular sentinel list header embedded inline (16 bytes: head cell pointer + element count), the game's SentinelList<T>. Proven on Profile.npcs/items: Profile::Profile 0x140289530 zeroes the pair, allocates a 0x18-byte sentinel through operator new, links it to itself (next = prev = self) and stores it at +0 while the count at +8 stays 0. The codec bound to those members (lProperty, vtable 0x140354b38, bound by serializeProfile_ 0x140297a60) walks the cells (next +0, prev +8, data +0x10) and keeps the element count at +8. The header does not own the elements; the sentinel's data word is never initialized. */
    struct DLL<ISerializable> *head; /* heap sentinel cell of the circular list; when the list is empty it is linked to itself and its data word is uninitialized */
    ulonglong count; /* element count excluding the sentinel; lProperty keeps it in step with the linked cells */
};

struct DLL<ISerializable> { /* Circular doubly-linked list cell (24 bytes) carrying an ISerializable pointer. Same cell shape as every other DLL<T>; it is the sentinel/node type of SentinelList<ISerializable> (Profile.npcs/items), whose codec lProperty 0x140354b38 walks next/prev/data and destroys each element through its own deleting destructor. */
    struct DLL<ISerializable> *next;
    struct DLL<ISerializable> *prev;
    struct ISerializable *data;
};

typedef struct SentinelList<Item> SentinelList<Item>, *PSentinelList<Item>;

typedef struct DLL<Item> DLL<Item>, *PDLL<Item>;

typedef struct Item Item, *PItem;

struct SentinelList<Item> { /* Intrusive doubly-linked list header for Item elements (16 bytes), the Item counterpart of SentinelList<ISerializable>, mirroring the same head+count shape Mark uses for m_intels. Proven by Location+0x338/0x340: the bound property is the New(0x38) list class (vtable PTR_LAB_140354b38, kind 4), the head is a New(0x18) self-linked cell whose data are New(0x50) Items created in AddAmmoToLocation 0x140110470, and the count at +8 is adjusted for every inserted or removed cell. */
    struct DLL<Item> *head; /* heap sentinel cell of the circular list; when the list is empty it is linked to itself and its data pointer is null. Location stores the cell returned by New(0x18) here (Location_InitBaseFields 0x1400f80d0 via New(0x18) self-link, Location_CopyConstructor 0x1400e41f0) and AddAmmoToLocation 0x140110470 walks it as a DLL<Item>. */
    ulonglong count; /* element count excluding the sentinel; AddAmmoToLocation 0x140110470 increments it per inserted cell and Location_ScalarDeletingDestructor 0x1400e7e80 decrements it per destroyed cell. */
};

struct DLL<Item> {
    struct DLL<Item> *next;
    struct DLL<Item> *prev;
    struct Item *data;
};

struct Item { /* Native ISerializable-derived inventory item, 80 bytes (0x50): DynNewSerializable 0x1402024e0 dispatches class code 0x20000000003 to New(0x50) + Item 0x140289020, and Item_Constructor 0x140293bb0 allocates the same 0x50. Own vtable ItemVFTABLE 0x1403692d8. Variant of the layout in Foundations.1.json for use after /_ISerializable/ISerializable has been extended to 0x48. */
    struct ISerializable base; /* ISerializable base, 0x48 bytes. Item 0x140289020 and Item_Constructor 0x140293bb0 call ISerializable::ISerializable, store &ItemVFTABLE 0x1403692d8, CopyString "Item" into classname and store code = CODE_ITEM. ItemVFTABLE 0x1403692d8 is 8 slots: 0 Item_ScalarDeletingDestructor 0x1401a8380, 1 _guard_check_icall 0x140005e70, 2 ISerializable::Serialize 0x140190820, 3 ISerializable::Deserialize 0x14018fa40, 4 0x140192950, 5 0x1401922b0, 6 0x1400055d0, 7 Item_RegisterIndexCountProperties 0x14023f880. */
    int m_index; /* Serialized as "m_index" through an IProperty bound to this+0x48 (Item_RegisterIndexCountProperties 0x14023f880). Item_Constructor 0x140293bb0 compares it against the requested item type while searching the owner's list at owner+0x2d0. */
    int m_count; /* Serialized as "m_count" (same registration, bound to this+0x4c). Item_Constructor adds the requested amount to it; the copy constructor 0x1401a46d0 copies 0x48 and 0x4c as two independent 4-byte values. */
};

typedef struct SentinelList<Link> SentinelList<Link>, *PSentinelList<Link>;

typedef struct SentinelListCell<Link> SentinelListCell<Link>, *PSentinelListCell<Link>;

struct SentinelListCell<Link> { /* One 40-byte cell of a SentinelList<Link>: the intrusive list links at +0/+8 and the Link payload inline at +0x10. Measured on Creature's four 40-byte-cell lists: Creature_Constructor 0x14005d390 allocates New(0x28) per sentinel, List_PushBackPayload24 0x140237810 allocates New(0x28) per pushed element and copies three qwords to cell+0x10..+0x28, and LinkedList_DestroyFreeHeader 0x14005e4f0 / LinkedList_ClearFree 0x140061dc0 walk the chain calling freeLinkMemory_ (the Link destructor, 0x140194d20) on cell+0x10 before free(cell). */
    struct SentinelListCell<Link> *next;
    struct SentinelListCell<Link> *prev;
    struct Link data; /* inline Link (24 bytes), not a pointer: the destroy helpers call Link::~Link on this address */
};

struct SentinelList<Link> { /* 16-byte header (sentinel-cell pointer + element count) of the game's sentinel list whose cells carry an inline Link (40-byte cells, see SentinelListCell<Link>). Same header shape as SentinelList<ISerializable>/SentinelList<Item>; the difference is the cell, which here inlines the payload instead of holding a pointer. Proven on Creature 0xA48/0xA58/0xB38/0x1558: the constructor stores 0 at +0/+8, allocates a self-linked New(0x28) sentinel and the count lives at +8 (List_PushBackPayload24 increments it), and the destructor dispatches each payload through Link::~Link. */
    struct SentinelListCell<Link> *head;
    ulonglong count;
};

typedef struct Creature Creature, *PCreature;

struct Creature { /* Highfleet 1.163 Creature - the ship class (class name "Creature", class code 0x2f, RTTI .?AVCreature@@, vtable 0x140354c40). 6736 bytes (0x1A50) proven by the class-code switch DynNewSerializable 0x1402024e0, which handles code 0x2F with New(0x1A50) followed by Creature_Constructor 0x14005d390. Parent is Body (2624); RTTI reports the chain Creature -> Body -> Node -> ISerializable -> IObject and the first call of the constructor is Body::Body_Constructor 0x140015ed0. Members from offset 0xA40 come from Creature_RegisterProperties 0x1400744b0 (vtable slot 7; 131 property registrations naming key, offset and width), Creature_InitBaseFields 0x140072b90, Creature_ResetStatAccumulators 0x140061e70, the copy routine copyOverCreature 0x14005f430 and the destructor 0x14005e6c0. Unnamed regions are undefined[N] holes commented with what is known; the three 480-byte arrays at 0xD88/0xF68/0x1148 are the largest open question. */
    struct Body base; /* Inherited prefix: parent is Body (2624 = 0xA40), NOT Node. Proven by RTTI: CreatureVFTABLE 0x140354c40 -> CompleteObjectLocator 0x140379ff8 -> ClassHierarchyDescriptor 0x14037a020 with numBaseClasses 5 and the chain .?AVCreature@@ -> .?AVBody@@ -> .?AVNode@@ -> .?AVISerializable@@ -> .?AVIObject@@ (numContainedBases 4,3,2,1,0). Also proven by the constructor 0x14005d390, whose first call is Body::Body_Constructor 0x140015ed0(this,1) before it overwrites the vptr with CreatureVFTABLE, and by the 88-slot CreatureVFTABLE (same slot count as BodyVFTABLE 0x140352a30, only 11 slots overridden). Every Creature-specific member starts at >= 0xA40. */
    undefined field1_0xa40[8]; /* Unidentified 8 bytes immediately after the Body base. Only the byte at +0xA40 is written (zero) by Creature_InitBaseFields 0x140072b90; the ctor 0x14005d390, the destructor 0x14005e6c0, the copy routine 0x14005f430 and the serializer Creature_RegisterProperties 0x1400744b0 never touch the rest. */
    struct SentinelList<Link> field2_0xa48; /* 16-byte SentinelList header whose cells are 40 bytes and carry an inline Link (see /_Containers/SentinelList<Link>). Proven by Creature_Constructor 0x14005d390 (New(0x28) self-linked sentinel, count at +8) plus LinkedList_DestroyFreeHeader 0x14005e4f0, which calls Link::~Link on cell+0x10 for every cell. */
    struct SentinelList<Link> field3_0xa58; /* 16-byte SentinelList header whose cells are 40 bytes and carry an inline Link (see /_Containers/SentinelList<Link>). Proven by Creature_Constructor 0x14005d390 (New(0x28) self-linked sentinel, count at +8) plus LinkedList_DestroyFreeHeader 0x14005e4f0, which calls Link::~Link on cell+0x10 for every cell. */
    struct Link m_escadra; /* Link installed with LinkVFTABLE by the constructor 0x14005d390, cleared by SetLink(this+0xA68,0) in Creature_InitBaseFields 0x140072b90, cleared first by the copy routine 0x14005f430 and released with Link::~Link by the destructor 0x14005e6c0. Only its id is serialized, as key "m_escadra.id" at +0xA78 (I64Property), so the name follows the key. */
    int m_escadra_index; /* Serialized as "m_escadra_index" (IProperty); cleared by InitBaseFields. */
    struct Vec2 m_landing_pos; /* Serialized as "m_landing_pos.x" (+0xA84) and "m_landing_pos.y" (+0xA88), both FProperty. The ctor clears all 8 bytes with one qword store. */
    undefined field7_0xa8c[4]; /* Unidentified 4 bytes between m_landing_pos and m_ship_name: no serializer key, no ctor write. */
    struct EscadraName m_ship_name; /* Serialized as "m_ship_name" (SProperty): buffer +0xA90, length +0xAA0, capacity +0xAA8 (layout confirmed by EscadraName). InitBaseFields stores "". */
    struct EscadraName m_type_name; /* Serialized as "m_type_name" (SProperty): buffer +0xAB0, length +0xAC0, capacity +0xAC8. */
    bool m_playable; /* Serialized as "m_playable" (BProperty); cleared by InitBaseFields. */
    undefined field11_0xad1[3]; /* Unidentified 3 bytes between m_playable and m_alignment. */
    float m_alignment; /* Serialized as "m_alignment" (FProperty); InitBaseFields stores 0. */
    struct EscadraName m_tarkhan; /* Serialized as "m_tarkhan" (SProperty): buffer +0xAD8, length +0xAE8, capacity +0xAF0. */
    struct Link field14_0xaf8; /* Link cleared by SetLink in Creature_InitBaseFields and released with Link::~Link by the destructor. No serializer key and no identified reader: role unknown. */
    struct Link field15_0xb10; /* Second un-keyed Link of the same pair (SetLink in InitBaseFields, Link::~Link in the destructor, no key). */
    undefined field16_0xb28[8]; /* Cleared with one qword store by InitBaseFields; not serialized. */
    undefined field17_0xb30[8]; /* Dword cleared by InitBaseFields at +0xB30; the following 4 bytes are never written. */
    struct SentinelList<Link> field18_0xb38; /* 16-byte SentinelList header whose cells are 40 bytes and carry an inline Link (see /_Containers/SentinelList<Link>). Proven by Creature_Constructor 0x14005d390 (New(0x28) self-linked sentinel, count at +8) plus LinkedList_DestroyFreeHeader 0x14005e4f0, which calls Link::~Link on cell+0x10 for every cell. */
    undefined field19_0xb48[4]; /* Dword cleared by InitBaseFields. */
    undefined field20_0xb4c[16]; /* Four 4-byte members, all initialized to -1.0f (0xBF800000) by InitBaseFields at +0xB4C/+0xB50/+0xB54/+0xB58. None is serialized and no reader was identified. This refutes the 1.151-era name hasPrimaries at +0xB54, which is a float here. */
    float m_radiation_extra; /* Serialized as "m_radiation_extra" (FProperty). InitBaseFields stores the result of an HGE virtual call (vtable +0x110) rather than a constant. */
    float m_repair_bonus; /* Serialized as "m_repair_bonus" (FProperty); InitBaseFields default 1.0f. */
    float m_repair_time; /* Serialized as "m_repair_time" (FProperty). */
    int m_repair_cost; /* Serialized as "m_repair_cost" (IProperty); InitBaseFields stores 0. */
    bool m_incity; /* Serialized as "m_incity" (BProperty); InitBaseFields clears it together with m_landing using one word store. */
    bool m_landing; /* Serialized as "m_landing" (BProperty). */
    undefined field27_0xb6e[2]; /* +0xB6E is zeroed as a single byte by InitBaseFields, +0xB6F is never written; no key. */
    float m_distance_scored; /* Serialized as "m_distance_scored" (FProperty); InitBaseFields default -1.0f. */
    float m_nomove; /* Serialized as "m_nomove" (FProperty); InitBaseFields stores 0. */
    undefined field30_0xb78[16]; /* Unidentified 16 bytes: InitBaseFields zeroes a byte at +0xB78 and a qword at +0xB7C (which also covers +0xB84). No serializer key. */
    undefined field31_0xb88[32]; /* Unidentified 32 bytes between the m_nomove block and the defaults written at +0xBA8; no serializer key, no InitBaseFields store. */
    undefined field32_0xba8[32]; /* Defaults block written by InitBaseFields 0x140072b90 only: float 1.0f at +0xBA8, zero qword at +0xBB0, zero dword at +0xBBC, zero word at +0xBC0, float 1.0f at +0xBC4. Nothing here is serialized and no reader was identified. */
    undefined field33_0xbc8[80]; /* Second defaults block: zero qword +0xBC8, zero dword +0xBD0, byte 1 at +0xBD4, qword 1 at +0xBD8, zero qwords +0xBE0/+0xBE8/+0xBF0/+0xBF8, zero dword +0xC00, float 1.0f +0xC04, float 0.5f +0xC08, zero qword +0xC10 (all from InitBaseFields 0x140072b90). Not serialized, meaning unknown. */
    bool m_flagship; /* Serialized as "m_flagship" (BProperty); InitBaseFields clears +0xC18/+0xC19 with one word store. */
    bool m_prize; /* Serialized as "m_prize" (BProperty). */
    undefined field36_0xc1a[2]; /* Unidentified 2 bytes between m_prize and the cleared block at +0xC1C. */
    undefined field37_0xc1c[80]; /* Ten qwords cleared one by one by InitBaseFields (+0xC1C, +0xC24, +0xC2C, +0xC34, +0xC3C, +0xC44, +0xC4C, +0xC54, +0xC5C, +0xC64); no serializer key and no reader identified. The 1.151-era name creatureId? at +0xC20 is refuted: the serialized creatureId lives at +0xC88. */
    undefined field38_0xc6c[20]; /* Cleared field by field by InitBaseFields: dword +0xC6C, dword +0xC70, word +0xC74, byte +0xC76, dword +0xC78, word +0xC7C. Not serialized. */
    double shipLoadTime; /* Serialized as "shipLoadTime" (DProperty, the only 8-byte property in this class). InitBaseFields stores the double -4.0. */
    longlong creatureId; /* Serialized as "creatureId" (I64Property); InitBaseFields stores 0. */
    bool m_isAutorepair; /* Serialized as "m_isAutorepair" (BProperty). */
    undefined field42_0xc91[3]; /* Unidentified 3 bytes between m_isAutorepair and m_damageCounter. */
    float m_damageCounter; /* Serialized as "m_damageCounter" (FProperty); InitBaseFields stores 0. The copy routine 0x14005f430 also re-registers this same key after copying the fields. */
    undefined field44_0xc98[8]; /* Unidentified 8 bytes between m_damageCounter and the EscadraName vector; not serialized. */
    struct CVec<EscadraName> field45_0xca0; /* 24-byte vector of EscadraName: the destructor 0x14005e6c0 frees its buffer after masking the byte length with ~0x1F, i.e. 0x20-byte elements. Popped through Creature_GetFirstOfVec0xCA0 0x14006c0e0 / Creature_PopFirstVecCA0 0x14006c440. No serializer key, no name recovered: role unknown. */
    undefined field46_0xcb8[8]; /* A 4-byte member initialized to 6.0f by InitBaseFields at +0xCB8; +0xCBC is never written. Not serialized. */
    struct EscadraName versionCompatibility; /* Serialized as "versionCompatibility" - the only registration built through SProperty_Constructor instead of the inline property/vfTable sequence, and the only key whose EscadraName is not touched by InitBaseFields. */
    undefined field48_0xce0[8]; /* Qword cleared by InitBaseFields; not serialized. */
    undefined field49_0xce8[8]; /* Byte cleared at +0xCE8 by InitBaseFields; the remaining 7 bytes are never written. */
    undefined field50_0xcf0[40]; /* Intrusive list head whose sentinel is allocated with New(0x10) by the constructor (a {next,prev} cell with no inline payload) and whose header the destructor frees with a single free() and no element loop. +0xCF8 (count) and +0xD00/+0xD08/+0xD10 are cleared by InitBaseFields. Header shape is {head, count} but the element type is unknown, so this stays a hole instead of a SentinelList. */
    float m_light_power; /* Serialized as "m_light_power" (FProperty); InitBaseFields stores 0. */
    float m_light_directional; /* Serialized as "m_light_directional" (FProperty); InitBaseFields default 1.0f. */
    float m_light_direction; /* Serialized as "m_light_direction" (FProperty); InitBaseFields default -1.0f. */
    undefined field54_0xd24[4]; /* Unidentified 4 bytes between the light members and the Link vector. */
    struct CVec<Link> field55_0xd28; /* 24-byte vector of Link: InitBaseFields destroys every element between +0xD28 and +0xD30 with Link::~Link and rewinds the end pointer; the destructor repeats the sweep. No serializer key, no name recovered. */
    struct Link field56_0xd40; /* Link cleared by SetLink(this+0xD40,0) in InitBaseFields and released with Link::~Link by the destructor; no serializer key, role unknown. */
    undefined field57_0xd58[16]; /* Two qwords cleared by InitBaseFields; not serialized. */
    float m_rad_seekness_timer; /* Serialized as "m_rad_seekness_timer" (FProperty). */
    float m_rest; /* Serialized as "m_rest" (FProperty). */
    undefined field60_0xd70[8]; /* Dword cleared by InitBaseFields at +0xD70; +0xD74 is never written. */
    struct SentinelList<ISerializable> field61_0xd78; /* List head bound by the constructor with a self-linked sentinel allocated with New(0x18) (a 24-byte DLL<ISerializable> cell); the destructor frees every cell and the pointer stored at cell+0x10. Not serialized; name unknown. */
    struct Vec2 field62_0xd88[60]; /* First of the three parallel 480-byte blocks that sit between the list at 0xD78 and the part-link vectors at 0x1330. Each block is 60 elements of 8 bytes: Creature_DebugDrawOverlay 0x140078300 walks exactly 60 elements with a 2-float stride from this base (bit pattern `lea rbx,[r14+0xd88]` at 0x140078549 for 0xD88, `lea rsi,[r14+0x1148]` at 0x14007868f for 0x1148) and feeds each pair to the world-space line/circle draw (HGE vtable slot 0x2c8) through SetAimRectZoom___ 0x... after adding the ship centre, i.e. a 2D world point per element; it draws the segment from element k of this block to element k of the block at 0xF68. All three blocks are cleared together, 120 bytes at a time, four records per block, by AiShipTick 0x140064b85 and AiShip_SteerController 0x14006cd45 (base register +0xd8c, stride 0x78, columns at -4/+0x1dc/+0x3bc = 0xD88/0xF68/0x1148). Creature_InitBaseFields 0x140072b90 clears the same 4x0x78 grid (the zero loop reached through `lea rax,[rdi+0xf6c]` at 0x140072DCA): it takes base `this+0xf6c` and stores zeros at -0x1E4..-0x174, -4..0x6C and +0x1DC..+0x24C, i.e. exactly the three columns above, and Creature_Constructor 0x14005d390 / Creature_CopyConstructor 0x14005c7a0 stamp every qword of all three blocks individually (0x14005D60B..0x14005DAFE, 0x14005CA2B..0x14005CF1E). Role is NOT established: a 32-bit-displacement scan of every page of 0x140001000..0x140090000, for both `[reg+disp32]` and `[reg+index*scale+disp32]` encodings, finds only those clears, the debug overlay and the 0x1328 pair in the 0xD88..0x1328 range, so no producer of the values was located. Typed from the proven element width and count only. */
    struct Vec2 field63_0xf68[60]; /* Second of the three parallel 480-byte blocks that sit between the list at 0xD78 and the part-link vectors at 0x1330. Each block is 60 elements of 8 bytes: Creature_DebugDrawOverlay 0x140078300 walks exactly 60 elements with a 2-float stride from this base (bit pattern `lea rbx,[r14+0xd88]` at 0x140078549 for 0xD88, `lea rsi,[r14+0x1148]` at 0x14007868f for 0x1148) and feeds each pair to the world-space line/circle draw (HGE vtable slot 0x2c8) through SetAimRectZoom___ 0x... after adding the ship centre, i.e. a 2D world point per element; it draws the segment from element k of the block at 0xD88 to element k of this block (the second half of that segment). All three blocks are cleared together, 120 bytes at a time, four records per block, by AiShipTick 0x140064b85 and AiShip_SteerController 0x14006cd45 (base register +0xd8c, stride 0x78, columns at -4/+0x1dc/+0x3bc = 0xD88/0xF68/0x1148). Creature_InitBaseFields 0x140072b90 clears the same 4x0x78 grid (the zero loop reached through `lea rax,[rdi+0xf6c]` at 0x140072DCA): it takes base `this+0xf6c` and stores zeros at -0x1E4..-0x174, -4..0x6C and +0x1DC..+0x24C, i.e. exactly the three columns above, and Creature_Constructor 0x14005d390 / Creature_CopyConstructor 0x14005c7a0 stamp every qword of all three blocks individually (0x14005D60B..0x14005DAFE, 0x14005CA2B..0x14005CF1E). Role is NOT established: a 32-bit-displacement scan of every page of 0x140001000..0x140090000, for both `[reg+disp32]` and `[reg+index*scale+disp32]` encodings, finds only those clears, the debug overlay and the 0x1328 pair in the 0xD88..0x1328 range, so no producer of the values was located. Typed from the proven element width and count only. */
    struct Vec2 field64_0x1148[60]; /* Third of the three parallel 480-byte blocks that sit between the list at 0xD78 and the part-link vectors at 0x1330. Each block is 60 elements of 8 bytes: Creature_DebugDrawOverlay 0x140078300 walks exactly 60 elements with a 2-float stride from this base (bit pattern `lea rbx,[r14+0xd88]` at 0x140078549 for 0xD88, `lea rsi,[r14+0x1148]` at 0x14007868f for 0x1148) and feeds each pair to the world-space line/circle draw (HGE vtable slot 0x2c8) through SetAimRectZoom___ 0x... after adding the ship centre, i.e. a 2D world point per element; it draws the segment from the ship centre (Vec2 returned by the Body bounds pass) to each element of this block, scaled by 0.5 and length-clamped, i.e. a direction/magnitude spoke per element. All three blocks are cleared together, 120 bytes at a time, four records per block, by AiShipTick 0x140064b85 and AiShip_SteerController 0x14006cd45 (base register +0xd8c, stride 0x78, columns at -4/+0x1dc/+0x3bc = 0xD88/0xF68/0x1148). Creature_InitBaseFields 0x140072b90 clears the same 4x0x78 grid (the zero loop reached through `lea rax,[rdi+0xf6c]` at 0x140072DCA): it takes base `this+0xf6c` and stores zeros at -0x1E4..-0x174, -4..0x6C and +0x1DC..+0x24C, i.e. exactly the three columns above, and Creature_Constructor 0x14005d390 / Creature_CopyConstructor 0x14005c7a0 stamp every qword of all three blocks individually (0x14005D60B..0x14005DAFE, 0x14005CA2B..0x14005CF1E). Role is NOT established: a 32-bit-displacement scan of every page of 0x140001000..0x140090000, for both `[reg+disp32]` and `[reg+index*scale+disp32]` encodings, finds only those clears, the debug overlay and the 0x1328 pair in the 0xD88..0x1328 range, so no producer of the values was located. Typed from the proven element width and count only. */
    struct Vec2 field65_0x1328; /* 8 bytes between the third 480-byte block and the part-link vectors, holding two floats: AiShipTick writes a float here (`movss [r14+0x1328]` at 0x14006545b) and AiShip_SteerController does the same (`movss [rdi+0x1328]` at 0x14006d561); Creature_DebugDrawOverlay loads both dwords (0x1400787c5 `[r14+0x132c]`, 0x1400787ce `[r14+0x1328]`) and draws them as one world-space point. Typed as a 2-float point; no serializer key, meaning not established. */
    struct CVec<Link> parts; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. The creature's attached-part list: Creature_CalculateStats 0x14007fcf0 iterates it element by element (0x14007fcf0+0x... loop at lVar10 = *[this+0x1330]) taking Link+8 as the Node*, summing returnMass into m_tele_mass 0x15B8 and calling Creature_AccumulatePartStats for every CODE_BODY; other consumers read it as the part set (Creature_ComputePartBounds 0x140070f20, Creature_CollectExtremeParts 0x1400702d0, Creature_EnablePartsWithSensors 0x1400796d0, Creature_SetPartsOwnerRef 0x14007a160, Creature_AiAutoExtinguish 0x1400812a0 read [this+0x1330]/[this+0x1338] directly). Rebuilt per recalculation. */
    struct CVec<Link> powerConsumers; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts that draw power: pushed when Stats.m_mdl_power (+0xDC) == 0 and m_mdl_power_need (+0xE0) != 0 (Creature_AccumulatePartStats 0x140071380, gate at 0x1400720xx), which also adds that need into m_tele_power_need 0x1630. Creature_CalculateStats then hands each of them the available-power ratio m_tele_power_real/m_tele_power_need into the part's +0x818, gated on the part's +0x80C (power switch) and +0x844 == 0. */
    struct CVec<Link> ammoConsumers; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts that consume ammunition: pushed when Stats.m_mdl_ammobox (+0xE8) == 0 and m_mdl_ammobox_need (+0xEC) != 0, which also adds the need into m_tele_ammobox_need 0x1660. Creature_CalculateStats runs three priority passes over it (Stats.m_mdl_ammobox_priority +0xF0) against the m_tele_ammobox_total 0x165C budget, setting the part's +0x820 activation. */
    struct CVec<Link> fuelTanks; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Fuel-carrying parts: pushed when Stats.m_category (+0xB0) bit 0 is set; the same block adds the part into m_tele_fuel_total 0x1638 and adds Stats.m_mdl_fuel_capacity (+0xC8, double) into m_tele_fuel_capacity 0x1640, and Creature_CalculateStats derives m_tele_fuel_on 0x1860 from the first live element. */
    struct CVec<Link> thrusters; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Engines/thrusters: pushed when Stats.m_mdl_thrust (+0xF8) != 0.0 and the part's m_mdl_covered (+0x848) == 0.0; the same block accumulates m_tele_thrust_left 0x1664 / m_tele_thrust_right 0x1668 (and the map variants from m_mdl_thrust_map +0xFC, m_mdl_at +0x100). Creature_CalculateStats sweeps it for the movement range min/max (0x1814/0x1818 from part +0x828/+0x82C, 0x181C from part +0x2EC, the flags 0x1828/0x182C) — it is also the count subtracted when normalising 0x1824. */
    struct CVec<Link> aaGuns0; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Guns that contribute anti-air value, first of two lists split by the part's +0x84C dword being 0 (this one) or non-zero (0x13C0). Pushed only when Stats.m_weapon_caliber (+0x144) and m_weapon_priority (+0x140) are both non-zero (0x1400716xx); the switch on m_weapon_caliber (cases 5, 0x0A, 0x0F, 0x14, 0x19, 0x1E, 0x28, 0x34) adds a caliber-dependent weight into m_tele_aavalue 0x1600. Whether +0x84C is a mount/slot index is not proven, so the split is described, not interpreted. */
    struct CVec<Link> aaGuns1; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Second half of the anti-air gun split: same m_weapon_caliber/m_weapon_priority gate and the same m_tele_aavalue 0x1600 weight, taken when the part's +0x84C != 0 (0x1400717xx). The +0x84C==0 / !=0 pair also selects the 0x1838 / 0x183C maximum-tracking dwords, which corroborates that the two lists are parallel. */
    struct CVec<Link> missileLaunchers; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts whose Body.m_logic is 1 or 0x84 (132) — the guided/anti-ship launchers (0x140071982/0x140071987) — gated additionally on the part's m_mdl_covered +0x848 == 0 and adding a fixed m_tele_firepower_missiles 0x15EC weight. AiShipTick fires from this list (missile launch path around 0x140065edb); runtime part dumps show m_logic 1 = MDL_MISSILE_01, 132 also observed on launchers. */
    struct CVec<Link> interceptors; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts whose Body.m_logic == 3 — the anti-air interceptor launchers (0x140071a3d), gated on m_mdl_covered +0x848 == 0. AiShipTick's air-defence path launches from this list (0x140065880, 0x140065f7f); a ship-mounted R-9 Sprint (MDL_MISSILE_03) has m_logic 3 and therefore lands here, not in 0x13D8. */
    struct CVec<Link> field75_0x1408; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Pushed when Stats.m_category (+0xB0) bit 0x800000 is set (checkShipPartFlagActive 0x140049470 tests exactly that dword). The same guard adds the part mass to 0x15C0 and its GetValue to 0x15D8 but touches no m_tele_* value, so the category's meaning is not established; no name. */
    struct CVec<Link> field76_0x1420; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Pushed when Stats.m_category (+0xB0) bit 0x2000000 is set; same shape as 0x1408 (mass to 0x15C0, value to 0x15D8, no m_tele_* result), so unnamed. */
    struct CVec<Link> bombCarriers; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts that contribute to m_tele_firepower_bombs: pushed when Stats.m_category (+0xB0) bit 0x200000 is set, and that same block adds a fixed weight into m_tele_firepower_bombs 0x15F0 (0x140071fxx). The category is proven by the destination it feeds; 'carrier' describes the role, not a recovered name. */
    struct CVec<Link> field78_0x1450; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts whose Body.m_logic == 0xD2 (210) (0x140072xxx), which additionally set the bSummarised flag used later in the same function. No m_tele_* value and no consumer found, so unnamed. */
    struct CVec<Link> fssParts; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Fire-suppression parts: pushed when a part-side fire-suppression value is non-zero, and the same block adds that part value into m_tele_fss_total 0x16A8 and Stats.m_mdl_fss_capacity (+0xF4) into m_tele_fss_capacity 0x16AC. Named after the m_tele_fss_* destination it feeds. */
    struct CVec<Link> crewQuarters; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Crew-supplying parts: pushed when Stats.m_mdl_crew_capacity (+0xD4) != 0 (0x140071fxx); the same block adds a part-supplied crew figure into m_tele_crew_total 0x17EC and Stats.m_mdl_crew_capacity (+0xD4) into m_tele_crew_capacity 0x17F0. The sibling m_mdl_crew_need (+0xD8) is summed into 0x17F4 without joining the list. */
    struct CVec<Link> lifesupportParts; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts with life support: pushed when Stats.m_mdl_lifesupport (+0x124) != 0.0 (0x1400722xx); the same block keeps a running maximum in 0x1830 and sums the part-side figure into 0x1834, which Creature_CalculateStats divides by this vector's element count (0x1400803xx: `[this+0x1834] / ((end-begin)/0x18)`), i.e. the list exists to average a life-support attribute over the supporting parts. */
    struct CVec<Link> nukeLaunchers; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Nuclear launchers: pushed when Stats.m_category bit 0x8000000 is set (0x1400724xx), and that block is what maintains m_tele_nukes 0x17CC, m_tele_nukes_n 0x17D0, m_tele_nukes_arm 0x17D4 and m_tele_nukes_range 0x17D8 from Stats.m_launched_range (+0x160) and m_missile_type (+0x164 == 2). */
    struct CVec<Link> craftHangars; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts whose Body.m_logic == 500 (0x1F4) — the aircraft/craft slots (0x140072xxx). This block adds m_tele_crafts 0x17DC (recomputed from this vector's own element count), m_tele_craft_range 0x17E0, m_tele_craft_min_range 0x17E4 and m_tele_craft_min_speed 0x17E8 and a fixed weight into m_tele_firepower_crafts 0x15F4; Creature_CalculateStats also toggles the part's +0x890 flag here. */
    struct CVec<Link> field84_0x14e0; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Pushed when Stats.m_category bit 0x4000000 is set; no m_tele_* value is derived and no consumer was found, so unnamed. */
    struct CVec<Link> field85_0x14f8; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Pushed when Stats.m_category bit 0x2000 (13) is set (0x140071cxx); this is the only such list without a mass/value side effect and nothing reads it in the analysed functions, so unnamed. */
    struct CVec<Link> field86_0x1510; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Parts chosen by Body.m_logic: Creature_CalculateStats pushes every part with m_logic == 0xD84 (3460) or 0x38E (910) here (0x14007fd5b region) in addition to calling Creature_AccumulatePartStats; the logic ids are not resolved, so unnamed. */
    struct CVec<Link> field87_0x1528; /* CVec<Link> header {begin,end,capacityEnd}; 24-byte Link elements, stride 0x18 proven by the LinkVec_EmplaceReallocate + Link_CopyConstructor pushes and by the 22-iteration Link::~Link sweep in Creature_Destructor 0x14005e6c0 and in Creature_ResetStatAccumulators 0x140061e70 (which rewinds every one of them before a recalculation). No serializer key. Swept in place by Creature_AccumulatePartStats 0x140071380 (loop after the m_category bit-0x2000 push): elements whose Link.node is null or whose node->state is 0 are removed and the following links re-pointed with ReassignLinkNode, so this list is prune-on-accumulate. No producer or reader of its contents was found, so unnamed. */
    undefined field88_0x1540[24]; /* 24 bytes freed with a single free() by the destructor 0x14005e6c0 - a vector whose element destructor is trivial, so no per-element sweep appears. Element type and element count are not established; left as a hole rather than typed CVec<...>. */
    struct SentinelList<Link> listRepairQueue; /* 16-byte SentinelList header whose cells are 40 bytes and carry an inline Link (see /_Containers/SentinelList<Link>). Proven by Creature_Constructor 0x14005d390 (New(0x28) self-linked sentinel, count at +8) plus LinkedList_DestroyFreeHeader 0x14005e4f0, which calls Link::~Link on cell+0x10 for every cell. */
    undefined field90_0x1568[32]; /* History-sample accumulators: Creature_RecordHistorySample 0x140080e90 accumulates into the floats at +0x4, +0xc, +0x14 and +0x1c of this region and treats +0x1c as the mean thrust sum. Slot types are not proven, so the region stays opaque. */
    struct SentinelList<ISerializable> field91_0x1588; /* List head bound by the constructor with a New(0x18) sentinel; the destructor frees each cell and the payload at cell+0x10. Not serialized; name unknown. */
    undefined field92_0x1598[32]; /* Four qwords cleared by the constructor 0x14005d390; not serialized. */
    float m_tele_mass; /* Serialized as "m_tele_mass" (FProperty). */
    float field94_0x15bc; /* Part mass subtotal for parts whose Stats.m_category (+0xB0) bit 2 is set: Creature_AccumulatePartStats 0x140071380 adds returnMass here when GetPartFlagsWord (0x1400457d0, = Stats+0xB0) has bit 1. Its partner 0x15D4 gets the same parts' GetValue. No serializer key, so no name. */
    float field95_0x15c0; /* Part mass subtotal for the weapon/launcher-class gates of Creature_AccumulatePartStats (missile launchers 0x13D8, interceptors 0x13F0, m_category bits 0x800000/0x2000000/0x200000, nukes 0x14B0, craft 0x14C8, logic 0xD2): every one of those blocks adds returnMass here and GetValue into 0x15D8. Creature_CalculateStats divides it by m_tele_mass 0x15B8 as the mass share inside the combat-value formula for m_tele_combatvalue 0x15F8. Category set is not resolved to names, so the field stays unnamed. */
    float fuelMass; /* Mass of the parts whose Stats.m_category (+0xB0) bit 0 is set — the fuel block of Creature_AccumulatePartStats, which simultaneously adds the part's m_mdl_fuel_capacity into m_tele_fuel_capacity 0x1640 and the part into the fuelTanks list 0x1378. Named after that proven category; partner value 0x15DC. */
    float field97_0x15c8; /* Part mass subtotal for parts that set the function-local bVar6 flag in Creature_AccumulatePartStats (set by the ammo/fss/radar blocks and by Body.m_logic 0xD2); the same flag adds GetValue into 0x15E0. The flag mixes several categories, so the field stays unnamed. */
    float field98_0x15cc; /* Part mass subtotal for parts whose Stats.m_category (+0xB0) bit 0x80 is set (first block of Creature_AccumulatePartStats, 0x14006db30+0x6x); GetValue goes to 0x15E4. Category meaning unresolved, so unnamed. */
    float m_tele_price; /* Serialized as "m_tele_price" (FProperty). */
    float field100_0x15d4; /* GetValue subtotal for the parts counted in 0x15BC (Stats.m_category bit 2). Unnamed: the category is a raw bit. */
    float field101_0x15d8; /* GetValue subtotal for the parts counted in 0x15C0 (weapon/launcher-class gates). Unnamed. */
    float fuelValue; /* GetValue subtotal for the parts counted in 0x15C4 (fuel tanks). Named after the proven category of its partner. */
    float field103_0x15e0; /* GetValue subtotal for the parts counted in 0x15C8. Unnamed. */
    float field104_0x15e4; /* GetValue subtotal for the parts counted in 0x15CC (Stats.m_category bit 0x80). Unnamed. */
    float m_tele_firepower_guns; /* Serialized as "m_tele_firepower_guns" (FProperty). */
    float m_tele_firepower_missiles; /* Serialized as "m_tele_firepower_missiles" (FProperty). */
    float m_tele_firepower_bombs; /* Serialized as "m_tele_firepower_bombs" (FProperty). */
    float m_tele_firepower_crafts; /* Serialized as "m_tele_firepower_crafts" (FProperty). */
    float m_tele_combatvalue; /* Serialized as "m_tele_combatvalue" (FProperty). */
    undefined field110_0x15fc[4]; /* Dword zeroed by InitBaseFields at +0x15FC; not serialized (the only gap in the 0x15E8..0x17F8 telemetry block). */
    float m_tele_aavalue; /* Serialized as "m_tele_aavalue" (FProperty). */
    float m_tele_dynamic; /* Serialized as "m_tele_dynamic" (FProperty). */
    float m_tele_dynamic_landing; /* Serialized as "m_tele_dynamic_landing" (FProperty). */
    float m_tele_dynamic_map; /* Serialized as "m_tele_dynamic_map" (FProperty). */
    float m_tele_dynamic_map_repaired; /* Serialized as "m_tele_dynamic_map_repaired" (FProperty). */
    float m_tele_airspeed; /* Serialized as "m_tele_airspeed" (FProperty). */
    float m_tele_signature; /* Serialized as "m_tele_signature" (FProperty). */
    float m_tele_signature_rd; /* Serialized as "m_tele_signature_rd" (FProperty). */
    float m_tele_signature_ir; /* Serialized as "m_tele_signature_ir" (FProperty). */
    float m_tele_fuel_time; /* Serialized as "m_tele_fuel_time" (FProperty). */
    float m_tele_power_total; /* Serialized as "m_tele_power_total" (FProperty). */
    float m_tele_power_total_repaired; /* Serialized as "m_tele_power_total_repaired" (FProperty). */
    float m_tele_power_need; /* Serialized as "m_tele_power_need" (FProperty). */
    float m_tele_power_real; /* Serialized as "m_tele_power_real" (FProperty). */
    double m_tele_fuel_total; /* Serialized as "m_tele_fuel_total" (DProperty, 8 bytes). */
    double m_tele_fuel_capacity; /* Serialized as "m_tele_fuel_capacity" (DProperty, 8 bytes). */
    double m_tele_fuel_need; /* Serialized as "m_tele_fuel_need" (DProperty, 8 bytes). */
    double m_tele_fuel_need_cr; /* Serialized as "m_tele_fuel_need_cr" (DProperty, 8 bytes). */
    bool m_tele_fuel_burn; /* Serialized as "m_tele_fuel_burn" (BProperty, the only 1-byte member of the telemetry block). */
    undefined field130_0x1659[3]; /* Unidentified 3 bytes between m_tele_fuel_burn and m_tele_ammobox_total. */
    float m_tele_ammobox_total; /* Serialized as "m_tele_ammobox_total" (FProperty). */
    float m_tele_ammobox_need; /* Serialized as "m_tele_ammobox_need" (FProperty). */
    float m_tele_thrust_left; /* Serialized as "m_tele_thrust_left" (FProperty). */
    float m_tele_thrust_right; /* Serialized as "m_tele_thrust_right" (FProperty). */
    float m_tele_thrust_left_landing; /* Serialized as "m_tele_thrust_left_landing" (FProperty). */
    float m_tele_thrust_right_landing; /* Serialized as "m_tele_thrust_right_landing" (FProperty). */
    float m_tele_thrust_left_map; /* Serialized as "m_tele_thrust_left_map" (FProperty). */
    float m_tele_thrust_left_map_repaired; /* Serialized as "m_tele_thrust_left_map_repaired" (FProperty). */
    float m_tele_thrust_right_map; /* Serialized as "m_tele_thrust_right_map" (FProperty). */
    float m_tele_thrust_right_map_repaired; /* Serialized as "m_tele_thrust_right_map_repaired" (FProperty). */
    float m_tele_at_left; /* Serialized as "m_tele_at_left" (FProperty). */
    float m_tele_at_right; /* Serialized as "m_tele_at_right" (FProperty). */
    float m_tele_hp; /* Serialized as "m_tele_hp" (FProperty). */
    float m_tele_hp_integral; /* Serialized as "m_tele_hp_integral" (FProperty). */
    float m_tele_hp_max; /* Serialized as "m_tele_hp_max" (FProperty). */
    float m_tele_radiation; /* Serialized as "m_tele_radiation" (FProperty). */
    int m_tele_parts; /* Serialized as "m_tele_parts" (IProperty, 4 bytes). */
    int m_tele_parts_integral; /* Serialized as "m_tele_parts_integral" (IProperty, 4 bytes). */
    undefined field149_0x16a4[4]; /* Dword zeroed by Creature_ResetStatAccumulators 0x140061e70 at +0x16A4; not serialized. */
    float m_tele_fss_total; /* Serialized as "m_tele_fss_total" (FProperty). */
    float m_tele_fss_capacity; /* Serialized as "m_tele_fss_capacity" (FProperty). */
    struct CVec<float> radarSectors; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_radar (+0x17A0). Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> trackingSectors; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_tracking (+0x17A8). Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> elintSectors; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_elint (+0x17B4). Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> irstSectors; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_irst (+0x17BC). Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> jammerSectors; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_jammer (+0x17C4); summed, not maxed. Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> radarSectorsRepaired; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_radar_repaired (+0x17A4). Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> trackingSectorsRepaired; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_tracking_repaired (+0x17AC). Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> elintSectorsRepaired; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_elint_repaired (+0x17B8). Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> irstSectorsRepaired; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_irst_repaired (+0x17C0). Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    struct CVec<float> jammerSectorsRepaired; /* 360-element float sector array (exactly 0x5A0 bytes): Creature_ResetStatAccumulators 0x140061e70 resizes it to 0x168 elements and Creature_MergeSectorArray 0x140061260 refuses to merge unless (end-begin)&~3 == 0x5A0 on both sides, storing floats. Fed from the part's own sector array (+0x510 of Body) per sector window. Result is stored into m_tele_jammer_repaired (+0x17C8); summed, not maxed. Not serialized (merged at runtime in Creature_AccumulatePartStats 0x140071380). */
    float m_tele_radar; /* Serialized as "m_tele_radar" (FProperty). */
    float m_tele_radar_repaired; /* Serialized as "m_tele_radar_repaired" (FProperty). */
    float m_tele_tracking; /* Serialized as "m_tele_tracking" (FProperty). */
    float m_tele_tracking_repaired; /* Serialized as "m_tele_tracking_repaired" (FProperty). */
    int m_tele_guiding_max; /* Serialized as "m_tele_guiding_max" (IProperty, 4 bytes). */
    float m_tele_elint; /* Serialized as "m_tele_elint" (FProperty). */
    float m_tele_elint_repaired; /* Serialized as "m_tele_elint_repaired" (FProperty). */
    float m_tele_irst; /* Serialized as "m_tele_irst" (FProperty). */
    float m_tele_irst_repaired; /* Serialized as "m_tele_irst_repaired" (FProperty). */
    float m_tele_jammer; /* Serialized as "m_tele_jammer" (FProperty). */
    float m_tele_jammer_repaired; /* Serialized as "m_tele_jammer_repaired" (FProperty). */
    int m_tele_nukes; /* Serialized as "m_tele_nukes" (IProperty, 4 bytes). */
    int m_tele_nukes_n; /* Serialized as "m_tele_nukes_n" (IProperty, 4 bytes). */
    int m_tele_nukes_arm; /* Serialized as "m_tele_nukes_arm" (IProperty, 4 bytes). */
    float m_tele_nukes_range; /* Serialized as "m_tele_nukes_range" (FProperty). */
    int m_tele_crafts; /* Serialized as "m_tele_crafts" (IProperty, 4 bytes). */
    float m_tele_craft_range; /* Serialized as "m_tele_craft_range" (FProperty). */
    float m_tele_craft_min_range; /* Serialized as "m_tele_craft_min_range" (FProperty). */
    float m_tele_craft_min_speed; /* Serialized as "m_tele_craft_min_speed" (FProperty). */
    int m_tele_crew_total; /* Serialized as "m_tele_crew_total" (IProperty, 4 bytes). */
    int m_tele_crew_capacity; /* Serialized as "m_tele_crew_capacity" (IProperty, 4 bytes). */
    int m_tele_crew_need; /* Serialized as "m_tele_crew_need" (IProperty, 4 bytes). */
    undefined field184_0x17f8[4]; /* Unreferenced dword in the telemetry block; not written by Creature_ResetStatAccumulators 0x140061e70 either. */
    float field185_0x17fc; /* Engine spool thrust sample, first bank: CreatureUpdate 0x14007eb50 tests `[this+0x17FC] + [this+0x1800] == 0` (decompiled as `param_1[0x300] + 0x17FC` at 0x14007ef16 region) to decide whether the ship is thrusting, and feeds the sum into the +0xBC4 spool ramp. Unnamed: only the pair's use as a bank sum is proven. */
    float field186_0x1800; /* Second half of the engine spool thrust sample (see 0x17FC): summed with it by CreatureUpdate 0x14007eb50 and accumulated into 0x15B4. */
    undefined field187_0x1804[8]; /* Unreferenced dwords between the thrust-sample pair and the 0x180C accumulator. */
    float field188_0x180c; /* Throttle-ish accumulator divided by a part count: AiShipTick 0x140062f90 compares `[this+0x180C] / local` against a speed threshold, and Creature_ResetStatAccumulators zeroes it before each recalculation. Unnamed. */
    undefined field189_0x1810[4]; /* Unreferenced dword; zeroed as part of the 8-byte store at 0x1810 by Creature_ResetStatAccumulators 0x140061e70. */
    float field190_0x1814; /* Per-axis movement-range minimum over the thrusters list 0x1390: Creature_CalculateStats sets it to 1e6 (0x497423F0) then reduces it with each part's +0x828; partner 0x1818 does the same with +0x82C. Axis/meaning not proven, so unnamed. */
    float field191_0x1818; /* Second per-axis movement-range minimum, reduced from each thruster's +0x82C (see 0x1814). Unnamed. */
    float field192_0x181c; /* Maximum over the thrusters list 0x1390 of the part's +0x2EC float (Creature_CalculateStats, max-tracking loop). Unnamed. */
    float field193_0x1820; /* Running maximum accumulated by Creature_AccumulatePartStats in the fuel block (m_category bit 0) from a part-supplied value; reached only when the part has a non-zero children count. Unnamed. */
    float field194_0x1824; /* Averaged accumulator: Creature_AccumulatePartStats adds a part-supplied float whenever Stats.m_mdl_thrust (+0xF8) == 0, and Creature_CalculateStats divides it by (part count - thrusters count). Unnamed. */
    bool field195_0x1828; /* Set to 1 by Creature_CalculateStats when any thruster part has a non-zero +0x810 float, and cleared by Creature_ResetStatAccumulators; a plain 1-byte flag with 3 bytes of alignment. */
    undefined field196_0x1829[3];
    float field197_0x182c; /* Set to 1.0 by Creature_CalculateStats when any thruster part has a non-zero +0x80C float, and zeroed by Creature_ResetStatAccumulators. Unnamed. */
    float field198_0x1830; /* Set to -1.0f by Creature_ResetStatAccumulators 0x140061e70 (0xBF800000 at +0x1830) and max-reduced in the life-support block of Creature_AccumulatePartStats from a part-supplied value. Unnamed. */
    float field199_0x1834; /* Sum of a per-part life-support figure, divided by the lifesupportParts 0x1498 element count by Creature_CalculateStats. Unnamed. */
    float field200_0x1838; /* Maximum tracked for the part's +0x84C == 0 half (its partner 0x183C covers the == 1 half): reduced from a part-supplied value and overwritten with 1e6 (0x43FA0000) when the part's ammo definition record has a non-zero +0x164. Unnamed. */
    float field201_0x183c; /* Second of the pair at 0x1838/0x183C: the same maximum/penalty logic as 0x1838, taken when the part's +0x84C dword is 1. Unnamed. */
    struct Vec2 field202_0x1840; /* Second world position, untyped until now: subtractFloats casts this address to Vec2 (Body_BuildPartInfoPanel 0x14001dd40) and Aircraft_SetInterceptSolution 0x14000e530 receives it as its position argument from AircraftLogic_Mode3_Bomber/Mode5_Egress. Distinct from Body.positionX/Y at 0x128. */
    struct Vec2 m_tele_b; /* Serialized as "m_tele_b.x" (+0x1848) and "m_tele_b.y" (+0x184C), both FProperty. */
    float m_tele_r; /* Serialized as "m_tele_r" (FProperty). */
    struct Vec2 field205_0x1854; /* Velocity paired with the position at 0x1840: passed as SetInterceptSolution's velocity argument and zeroed as a single qword by Creature_Constructor 0x14005d390 and Creature_CopyConstructor 0x14005c7a0. */
    undefined field206_0x185c[4]; /* The qword zeroed at +0x185C also clears the four sensor flags at +0x1860; these 4 bytes themselves carry no key. */
    bool m_tele_fuel_on; /* Serialized as "m_tele_fuel_on" (BProperty). */
    bool m_tele_weapons_on; /* Serialized as "m_tele_weapons_on" (BProperty). */
    bool m_tele_sensors_on; /* Serialized as "m_tele_sensors_on" (BProperty). */
    bool m_tele_lifesupport_on; /* Serialized as "m_tele_lifesupport_on" (BProperty). */
    undefined field211_0x1864[4]; /* Unidentified 4 bytes before the eight card/bio strings. */
    struct EscadraName m_card_caption; /* Serialized as "m_card_caption" (SProperty): buffer +0x1868, length +0x1878, capacity +0x1880. InitBaseFields clears all eight card/bio strings to "" and the copy routine 0x14005f430 copies all eight with CopyString. */
    struct EscadraName m_card_main; /* Serialized as "m_card_main" (SProperty): buffer +0x1888, length +0x1898, capacity +0x18A0. InitBaseFields clears all eight card/bio strings to "" and the copy routine 0x14005f430 copies all eight with CopyString. */
    struct EscadraName m_card_arma; /* Serialized as "m_card_arma" (SProperty): buffer +0x18A8, length +0x18B8, capacity +0x18C0. InitBaseFields clears all eight card/bio strings to "" and the copy routine 0x14005f430 copies all eight with CopyString. */
    struct EscadraName m_card_aux; /* Serialized as "m_card_aux" (SProperty): buffer +0x18C8, length +0x18D8, capacity +0x18E0. InitBaseFields clears all eight card/bio strings to "" and the copy routine 0x14005f430 copies all eight with CopyString. */
    struct EscadraName m_card_modules; /* Serialized as "m_card_modules" (SProperty): buffer +0x18E8, length +0x18F8, capacity +0x1900. InitBaseFields clears all eight card/bio strings to "" and the copy routine 0x14005f430 copies all eight with CopyString. */
    struct EscadraName m_bio_caption; /* Serialized as "m_bio_caption" (SProperty): buffer +0x1908, length +0x1918, capacity +0x1920. InitBaseFields clears all eight card/bio strings to "" and the copy routine 0x14005f430 copies all eight with CopyString. */
    struct EscadraName m_bio_main; /* Serialized as "m_bio_main" (SProperty): buffer +0x1928, length +0x1938, capacity +0x1940. InitBaseFields clears all eight card/bio strings to "" and the copy routine 0x14005f430 copies all eight with CopyString. */
    struct EscadraName m_bio_snapshot; /* Serialized as "m_bio_snapshot" (SProperty): buffer +0x1948, length +0x1958, capacity +0x1960. InitBaseFields clears all eight card/bio strings to "" and the copy routine 0x14005f430 copies all eight with CopyString. */
    undefined field220_0x1968[16]; /* Live in part, contrary to 'unclaimed': Creature_CopyDesignBlock 0x140073900 writes dwords at +0x0, +0x4 and +0xc from the source's +0x80/+0x84/+0x88, and Creature_UpdateDesignStats 0x140079c20 stores 1.0f at +0x0. +0x8 is never written, and the qword at 0x1978 that follows is untouched; neither slot's type is proven, so the region stays opaque. */
    undefined field221_0x1978[8]; /* Double initialized to -4.0 by InitBaseFields (one qword store 0xC010000000000000); not serialized. */
    int m_init_parts; /* Serialized as "m_init_parts" (IProperty, 4 bytes) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    int m_init_parts_integral; /* Serialized as "m_init_parts_integral" (IProperty, 4 bytes) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    int m_init_parts_expendables; /* Serialized as "m_init_parts_expendables" (IProperty, 4 bytes) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    float m_init_hp; /* Serialized as "m_init_hp" (FProperty) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    float m_init_hp_integral; /* Serialized as "m_init_hp_integral" (FProperty) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    float m_init_fuel; /* Serialized as "m_init_fuel" (FProperty) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    float m_init_power; /* Serialized as "m_init_power" (FProperty) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    float m_init_price; /* Serialized as "m_init_price" (FProperty) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    float m_init_dynamic; /* Serialized as "m_init_dynamic" (FProperty) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    int m_init_nukes; /* Serialized as "m_init_nukes" (IProperty, 4 bytes) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    int m_init_crafts; /* Serialized as "m_init_crafts" (IProperty, 4 bytes) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    int m_init_missiles; /* Serialized as "m_init_missiles" (IProperty, 4 bytes) - the design-time stat snapshot, all zeroed by InitBaseFields. */
    undefined field234_0x19b0[8]; /* InitBaseFields writes a zero dword at +0x19B0 and FLT_MAX (0x7F7FFFFF) at +0x19B4; no serializer key. */
    struct SentinelList<ISerializable> listDesignsHistory; /* Serialized as "listDesignsHistory"; its property vtable is only labelled PTR_LAB_140354b38, so the element type is unproven. The constructor binds a New(0x18) self-linked sentinel and the destructor walks the list, calls vtable slot +0x48 on each payload and deletes it. Typed SentinelList<ISerializable> for the 16-byte header. */
    bool wasAddedToPlayerEscadra; /* Serialized as "wasAddedToPlayerEscadra" (BProperty); InitBaseFields clears it. */
    undefined field237_0x19c9[7]; /* Unidentified 7 bytes before the inline Captain object. */
    struct Captain captain; /* Serialized as "captain" (ObjectProperty<Captain>, code 0xF) pointing at this+0x19D0, and the constructor 0x14005d390 builds the object in place with Captain_ConstructorDefault 0x14005c730 (classname "Captain", class code 0x4000000000000, vtable 0x140354bf8). Size 0x50 is bounded on both sides: Captain's constructor writes +0x48 and +0x4C, and the next serialized member (m_moral) sits at +0x1A20. */
    float m_moral; /* Serialized as "m_moral" (FProperty); InitBaseFields stores 0. */
    undefined field240_0x1a24[4]; /* The qword cleared at +0x1A24 covers this dword and m_xp; on its own it has no key. */
    float m_xp; /* Serialized as "m_xp" (FProperty). */
    undefined field242_0x1a2c[4]; /* Dword cleared by InitBaseFields just before m_promotions. */
    struct CVec<int> m_promotions; /* Serialized as "m_promotions" (VIProperty = vector<int>, code 8): 24-byte header at +0x1A30..+0x1A48 with 4-byte elements. InitBaseFields rewinds end=begin and the destructor frees the buffer with a 4-byte stride mask. */
    undefined field244_0x1a48[8]; /* Trailing 8 bytes of the 6736-byte allocation: InitBaseFields clears the dword at +0x1A48, +0x1A4C is never written, and nothing in the serializer covers this range. This is where the saved 6456-byte length was short: 0x1A50 - 0x1A48 = 8 bytes. */
};

typedef struct CreatureVFTABLE CreatureVFTABLE, *PCreatureVFTABLE;

struct CreatureVFTABLE { /* 140328a78 */
    struct BodyVFTABLE bodyVfTable;
};

typedef struct DLL<Body> DLL<Body>, *PDLL<Body>;

struct DLL<Body> {
    struct DLL<Body> *next;
    struct DLL<Body> *prev;
    struct Body *data;
};

typedef struct DLL<Missile> DLL<Missile>, *PDLL<Missile>;

typedef struct Missile Missile, *PMissile;

typedef struct Launched Launched, *PLaunched;

typedef struct Mark Mark, *PMark;

struct DLL<Missile> {
    struct DLL<Missile> *next;
    struct DLL<Missile> *prev;
    struct Missile *data;
};

struct Mark { /* Highfleet 1.163 strategic-map mark base record (moved from the root category, where it was a 1-byte stub, to /_Mark next to MarkVFTABLE): ISerializable -> Node -> Mark. 584 bytes (0x248), proven by DynNewSerializable 0x1402024e0 case 0x47 (New(0x248) then Mark::Mark 0x1400e46f0) - the same dispatcher allocates Node as 0x128 and Body as 0xa40. Own members start at 0x130 right after Node's 296 bytes. Children: Location (0x370), Launched (0x2f0), Escadra (0x618), all of which start from Mark::Mark. 28 properties are registered by the Mark override 0x140103b10; the class code is 0x47. */
    struct Node base; /* Inherited prefix, 296 = 0x128. Parent proven by Mark::Mark 0x1400e46f0, whose first call is Node::Node 0x14027f200 (LEA [0x14035e040] installs MarkVFTABLE right after), and by DynNewSerializable 0x1402024e0 case 0x47: New(0x248) + Mark::Mark. The same dispatcher allocates Node as New(0x128), so a 0x248-byte Mark whose own members start at 0x130 cannot contain a Body. */
    float alignment; /* serialized as m_alignment (FProperty bound to this+0x128 by the Mark register-properties override 0x140103b10, MarkVFTABLE 0x14035e040 slot 7). Mark_InitBaseFields 0x1400f8370 zeroes it with MOV dword [RDI+0x128],0. */
    undefined field2_0x12c[4]; /* Unidentified 4 bytes between m_alignment and m_codename. Neither Mark_InitBaseFields 0x1400f8370, Mark::Mark 0x1400e46f0, Mark_Destructor 0x1400e5340 nor Mark::Mark_UpdateIntel 0x140119140 touch 0x12c. */
    struct EscadraName codename; /* serialized as m_codename (SProperty bound to this+0x130). SSO triple initialised by Mark::Mark 0x1400e46f0 (buffer 0x130, length 0x140, capacity 0x148) and released by Mark_Destructor 0x1400e5340 (the 0x148/0x130/0x140 _Tidy block). */
    struct Vec2 position; /* serialized as m_position.x / m_position.y (two FProperties bound to this+0x150 and this+0x154). Copied as one 8-byte value: Escadra_ClearMapModeFields 0x1400f9170 does MOV qword [escadra+0x2d0],[escadra+0x150], and Escadra_BuildRoutePath 0x1400f1940 compares [this+0x150]/[this+0x154] against location positions. */
    float velocity; /* serialized as m_velocity (FProperty at this+0x158). Zeroed by Mark_InitBaseFields 0x1400f8370. */
    float course; /* serialized as m_course (FProperty at this+0x15c). Zeroed by Mark_InitBaseFields 0x1400f8370. */
    undefined field7_0x160[8]; /* Unidentified 8 bytes. Mark::Mark 0x1400e46f0 zeroes the whole qword at 0x160, but no serializer registration and no reader was found. */
    float altitude; /* serialized as m_altitude (FProperty at this+0x168). Escadra's own registration 0x1400feb90 re-binds the same offset; Escadra_ClearMapModeFields 0x1400f9170 zeroes it and Escadra_ApplyMapModeFields 0x1400f92b0 sets it to 9000.0 (0x460ca000). */
    float field9_0x16c; /* Default FLT_MAX: Mark_InitBaseFields 0x1400f8370 stores 0x7f7fffff at 0x16c. Not serialized by any of the four register-properties overrides; semantics unknown (hypothesis: a signature/reaction ceiling next to m_altitude). */
    undefined field10_0x170[4]; /* Unidentified 4 bytes between the 0x16c default and m_signature at 0x174. */
    float signature; /* serialized as m_signature (FProperty at this+0x174). */
    float signatureRadar; /* serialized as m_signature_rd (FProperty at this+0x178): radar-band component of the same signature the radar code sums. */
    float signatureInfrared; /* serialized as m_signature_ir (FProperty at this+0x17c). */
    float jammerOn; /* serialized as m_jammer_on (FProperty at this+0x180). */
    float jammingCom; /* serialized as m_jamming_com (FProperty at this+0x184). */
    float unready; /* serialized as m_unready (FProperty at this+0x188). Countdown driven by Mark::Mark_UpdateIntel 0x140119140: [this+0x188] is decremented by the elapsed hours and compared against m_reaction_time. */
    float reactionTime; /* serialized as m_reaction_time (FProperty at this+0x18c). Escadra_ClearMapModeFields 0x1400f9170 rerolls it between 900 and 2700 and Escadra_ApplyMapModeFields 0x1400f92b0 between 300 and 600. */
    float alert; /* serialized as m_alert (FProperty at this+0x190; the decompiler prints this offset as decimal 400). Mark::Mark_UpdateIntel 0x140119140 keeps it as the current alert level and compares it with m_reaction_time. */
    float contactTime; /* serialized as m_contact_time (FProperty at this+0x194). */
    int contactType; /* serialized as m_contact_type (IProperty at this+0x198). */
    int endwarTag; /* serialized as m_endwar_tag (IProperty at this+0x19c). */
    float radFreq; /* serialized as m_rad_freq (FProperty at this+0x1a0): radio frequency of the morse broadcast described by the m_rad_* block. */
    byte radOn; /* serialized as m_rad_on (BProperty at this+0x1a4). Raw flag byte, not bool; Mark_InitBaseFields 0x1400f8370 clears the word at 0x1a4, covering this byte and radEncrypted. */
    byte radEncrypted; /* serialized as m_rad_encrypted (BProperty at this+0x1a5). Raw flag byte; cleared by the same word store at 0x1a4. */
    undefined field25_0x1a6[2]; /* Unidentified 2 bytes between the two radio flag bytes and m_rad_text. */
    struct EscadraName radText; /* serialized as m_rad_text (SProperty bound to this+0x1a8; the decompiler inlines the SSO copy, reading the length at 0x1b8 and the capacity at 0x1c0). SSO triple initialised by Mark::Mark 0x1400e46f0, released by Mark_Destructor 0x1400e5340. */
    int radId; /* serialized as m_rad_id (IProperty at this+0x1c8). The radio-broadcast id compared as (byte)code & 0xc7 == 0xc7 in Mark::Mark_UpdateIntel 0x140119140; zeroed by Mark_InitBaseFields 0x1400f8370. */
    float radDuration; /* serialized as m_rad_duration (FProperty at this+0x1cc). */
    float radTimer; /* serialized as m_rad_timer (FProperty at this+0x1d0). */
    float radDistance; /* serialized as m_rad_distance (FProperty at this+0x1d4). */
    struct EscadraName quest; /* serialized as m_quest (SProperty bound to this+0x1d8). SSO triple initialised by Mark::Mark 0x1400e46f0 and released by Mark_Destructor 0x1400e5340. */
    struct SentinelList<ISerializable> intels; /* serialized as m_intels through the 0x38-byte list property class (PTR_LAB_140354b38) with kind code 4. Intrusive list header, head at 0x1f8 and count at 0x200: Mark::Mark 0x1400e46f0 self-links a New(0x18) sentinel into 0x1f8, Mark_Destructor 0x1400e5340 walks it destroying each cell's data object through its deleting destructor, Mark::Mark_UpdateIntel 0x140119140 walks the same list and calls Escadra_AddIntelEntry for each revealed contact. */
    int markInitId; /* Id returned by the global named-object registration 0x1400560c0 when Mark registers its "MARK_INIT" prototype; Mark_InitBaseFields 0x1400f8370 stores record[0] here (MOV ECX,[RAX]; MOV [RDI+0x208],ECX). The record layout is {int id; EscadraName name; int tag} - the writer 0x140054020 stores an id, a copied key string at +8 and a caller-supplied dword at +0x28. Not registered with any serializer. */
    undefined field34_0x20c[4]; /* Unidentified 4 bytes between the two MARK_INIT scalars and the record's string. */
    struct EscadraName markInitName; /* EscadraName copy of the registration key: Mark_InitBaseFields 0x1400f8370 calls stringCopyWithMemoryFree 0x140017d90 with destination this+0x210 and source record+8, and Mark_Destructor 0x1400e5340 releases it through the EscadraName destructor 0x140017c90 (passed as this+0x208 because that helper's string starts 8 bytes in). Holds "MARK_INIT" for every Mark; no serializer key. */
    int markInitKind; /* Tag dword of the registration record (record+0x28): Mark_InitBaseFields 0x1400f8370 does MOV EAX,[RBX+0x28]; MOV [RDI+0x230],EAX. Mark passes 0 as the registration's 4th argument (XOR R9D,R9D before CALL 0x1400560c0), so this is always 0 for a Mark. hypothesis: a type/kind tag; not registered with any serializer. */
    undefined field37_0x234[4]; /* Unidentified 4 bytes between the MARK_INIT dword and the trailing qword. */
    undefined field38_0x238[8]; /* Unidentified 8 bytes: zeroed by Mark::Mark 0x1400e46f0 and by Mark_InitBaseFields 0x1400f8370, never registered, never read. */
    undefined field39_0x240[8]; /* Trailing 8 bytes of the 0x248 allocation. No constructor, initialiser, destructor, serializer registration or reader references 0x240; most likely tail padding. */
};

struct Launched { /* Highfleet 1.163 launched-missile guidance base record: ISerializable -> Node -> Mark -> Launched. 752 bytes (0x2f0). The length is pinned from both sides: Launched_Constructor 0x1400e4150 starts from Mark::Mark (Mark is 0x248, so the first own member is 0x248) and Missile::Missile 0x1400e47e0 writes its own first member at 0x2f0, which is exactly where the third embedded Link ends. 20 properties are registered by the Launched override 0x140101bd0 (LaunchedVFTABLE 0x14035e808 slot 7). MissileVFTABLE 0x14035e998 and LaunchedVFTABLE 0x14035e808 both hold 49 slots, the same table length as Mark's, so Launched adds no virtuals. */
    struct Mark base; /* Inherited prefix, 584 = 0x248. Parent proven by Launched_Constructor 0x1400e4150, whose first call is Mark::Mark 0x1400e46f0 before it installs LaunchedVFTABLE 0x14035e808, and by Mark_Destructor's counterpart Launched_Destructor 0x1400e5290, which chains Mark_Destructor 0x1400e5340. The first own member is at 0x248, which is exactly the size DynNewSerializable 0x1402024e0 allocates for class code 0x47 (Mark). */
    int count; /* serialized as m_count (IProperty at this+0x248) - the missile salvo count. Launched register-properties 0x140101bd0 (LaunchedVFTABLE 0x14035e808 slot 7). */
    float range; /* serialized as m_range (FProperty at this+0x24c). */
    float radarRange; /* serialized as m_radar_range (FProperty at this+0x250). */
    float radarCone; /* serialized as m_radar_cone (FProperty at this+0x254). */
    float jammed; /* serialized as m_jammed (FProperty at this+0x258; the decompiler prints the offset as decimal 600). */
    struct Vec2 targetPos; /* serialized as m_target_pos.x / m_target_pos.y (FProperties at this+0x25c and this+0x260). Launched_Constructor 0x1400e4150 zeroes both with one qword store. */
    undefined field7_0x264[4]; /* Unidentified 4 bytes between m_target_pos and the m_target Link. Launched_Constructor 0x1400e4150 starts the m_target initialisation at 0x268, so 0x264 belongs to no initialised member. */
    struct Link target; /* serialized as m_target.id (I64Property bound to this+0x278, i.e. the Link's id field at +0x10). Launched_Constructor 0x1400e4150 installs LinkVFTABLE 0x140352310 here and the destructor 0x1400e5290 releases the link through freeLinkMemory_. */
    struct Link aimer; /* serialized as m_aimer.id (I64Property at this+0x290). Second embedded Link, initialised and released exactly like m_target. */
    int searchState; /* serialized as m_search_state (IProperty at this+0x298). */
    int homingType; /* serialized as m_homming_type (IProperty at this+0x29c) - the game's own misspelling of the key is preserved in the comment, the member keeps camelCase. */
    byte slowTarget; /* serialized as m_slow_target (BProperty at this+0x2a0). Raw flag byte; Launched_Constructor 0x1400e4150 never writes it, so the default is whatever operator new returns. */
    undefined field13_0x2a1[3]; /* Unidentified 3 bytes between the slow-target flag and m_velocity_max. */
    float velocityMax; /* serialized as m_velocity_max (FProperty at this+0x2a4). */
    float accelerationTime; /* serialized as m_acceleration_time (FProperty at this+0x2a8). */
    float agility; /* serialized as m_agility (FProperty at this+0x2ac). */
    float health; /* serialized as m_health (FProperty at this+0x2b0). */
    undefined field18_0x2b4[4]; /* Unidentified 4 bytes between m_health and the m_oid string. */
    struct EscadraName oid; /* serialized as m_oid (SProperty bound to this+0x2b8). SSO triple initialised by Launched_Constructor 0x1400e4150 (length 0x2c8 = 0, capacity 0x2d0 = 0xf) and released by Launched_Destructor 0x1400e5290. */
    struct Link originalTarget; /* serialized as originalTarget.id (I64Property at this+0x2e8). Third embedded Link; Launched_Constructor 0x1400e4150 installs LinkVFTABLE at 0x2d8 and the destructor frees it. Last member: 0x2d8+24 = 0x2f0, which is where Missile's own members start. */
};

struct Missile { /* Highfleet 1.163 missile record: ISerializable -> Node -> Mark -> Launched -> Missile. 776 bytes (0x308), confirmed by allocation (DynNewSerializable 0x1402024e0 compares class code 0x400000001047 and calls New(0x308) then secondMissileInit 0x1400e48a0) and by layout (Launched's last Link ends at 0x2f0, the five own floats end at 0x304, 4 trailing bytes). The saved 1.151 layout had the right size but inlined a Body-shaped inheritance prefix; the real chain is ISerializable/Node/Mark/Launched and Missile's own members are only these 5 floats. Missile::Missile sets class code 0x400000001047 and classname "Missile"; the 5 properties are registered by the function labelled createMissileOnMap_ at 0x140104690 (MissileVFTABLE 0x14035e998 slot 7). */
    struct Launched base; /* Inherited prefix, 752 = 0x2f0. Missile is a Launched child, NOT a Body child: Missile::Missile 0x1400e47e0 calls Launched_Constructor 0x1400e4150 and Missile_ScalarDeletingDestructor 0x1400e81d0 chains Launched_Destructor 0x1400e5290. The class chain is therefore ISerializable -> Node -> Mark -> Launched -> Missile, nothing to do with Body's 2624 bytes. The constructor's first own store is at 0x2f0, exactly where Launched ends. */
    float explosive; /* serialized as m_explosive (FProperty bound to this+0x2f0 by Missile's register-properties override = MissileVFTABLE 0x14035e998 slot 7, the function labelled createMissileOnMap_ at 0x140104690). Zeroed by Missile::Missile 0x1400e47e0 with one qword store covering this float and launchPos.x, and overwritten from the source record in the copy path: MOV EAX,[RBX+0x2f0]. */
    struct Vec2 launchPos; /* serialized as m_launch_pos.x / m_launch_pos.y (FProperties at this+0x2f4 and this+0x2f8). The copy path moves both floats with one MOVSD qword [RBX+0x2f4]. */
    struct Vec2 waypoint; /* serialized as m_waypoint.x / m_waypoint.y (FProperties at this+0x2fc and this+0x300). Zeroed by Missile::Missile 0x1400e47e0. */
    undefined field4_0x304[4]; /* Trailing 4 bytes of the 776-byte allocation. Missile::Missile 0x1400e47e0 stops at 0x300, the copy constructor copies only 0x2f0/0x2f4, and the five registered FProperties end at 0x304. Most likely padding to the 8-byte-aligned allocation size; no reader found. */
};

typedef struct DLL<NPC> DLL<NPC>, *PDLL<NPC>;

typedef struct NPC NPC, *PNPC;

struct NPC { /* Highfleet 1.163 NPC record (ISerializable-derived, NOT a Node). 344 bytes (0x158), proven twice: DynNewSerializable 0x1402024e0 dispatches class code 0x1000000003 (CODE_NPC) to New(0x158)+constructor 0x140289280, and NPC_ConstructRecord 0x14028b960 also allocates New(0x158). Members map one-to-one onto the 41 properties Npc_RegisterProperties 0x14023fbd0 binds (keys m_loyalty, m_name, m_fullname, m_description, m_location, m_ship_first, m_ship_first_seed, m_diplomacy..m_tarkhan, m_nation, m_female, m_age, m_arch_*, m_char_*, m_char_*_known). */
    struct ISerializable base; /* Inherited prefix. Parent is ISerializable (72 = 0x48), NOT Node: the NPC constructor 0x140289280 calls ISerializable::ISerializable and then installs NPCVFTABLE 0x1403694b8, whose table has the same 8 slots as every ISerializable vtable (slots 0/1 dtor pair, 2/3 shared generic serialize/deserialize, 7 = Npc_RegisterProperties 0x14023fbd0). A Node-derived class would have a 44-slot table and Node members here. */
    int loyalty; /* serialized as m_loyalty (Npc_RegisterProperties 0x14023fbd0 registers an IProperty bound to this+0x48). Npc_Constructor 0x140292fa0 zeroes it (MOV dword [RBX+0x48],0); NPC_GetRank 0x140295280 divides it by 3 to derive the NPC rank, and Dialog_BuildNpcStatusPanel 0x1401c3de0 reads it for the status panel. */
    undefined field2_0x4c[4]; /* Unidentified 4 bytes between m_loyalty and m_name. Npc_Constructor 0x140292fa0, NPC_Destructor 0x1401a5fc0 and Npc_RegisterProperties 0x14023fbd0 never touch it; no analysed reader found. */
    struct EscadraName name; /* serialized as m_name (SProperty bound to this+0x50 in Npc_RegisterProperties 0x14023fbd0). Set by Npc_Constructor 0x140292fa0 and, when the caller passes a display name, by the constructor 0x140289280 (CopyString into this+0x50); freed by NPC_Destructor 0x1401a5fc0. */
    struct EscadraName fullname; /* serialized as m_fullname (SProperty at this+0x70). The constructor 0x140289280 replaces it with the formatted display string returned by Gui_DisplayStringOnUI; freed by NPC_Destructor 0x1401a5fc0; read by Dialog_BuildNpcStatusPanel 0x1401c3de0. */
    struct EscadraName description; /* serialized as m_description (SProperty at this+0x90). Filled from PlayRadioSound_("HELLO_DESCRIPTION", ...) by Npc_Constructor 0x140292fa0; freed by NPC_Destructor 0x1401a5fc0. */
    struct EscadraName location; /* serialized as m_location (SProperty at this+0xb0). Zero-initialised by the constructor 0x140289280 and by Npc_Constructor 0x140292fa0; freed by NPC_Destructor 0x1401a5fc0. */
    struct EscadraName shipFirst; /* serialized as m_ship_first (SProperty at this+0xd0), default "unassigned" copied from 0x14036d598 (11 chars) by Npc_Constructor 0x140292fa0; freed by NPC_Destructor 0x1401a5fc0. */
    int shipFirstSeed; /* serialized as m_ship_first_seed (IProperty at this+0xf0); zeroed by Npc_Constructor 0x140292fa0. */
    byte diplomacy; /* serialized as m_diplomacy (BProperty at this+0xf4). Raw flag byte, not bool; Npc_Constructor 0x140292fa0 stores a 4-byte 0x101 at 0xf4, i.e. this flag and greetings default to 1. */
    byte greetings; /* serialized as m_greetings (BProperty at this+0xf5). Raw flag byte; defaults to 1 (see the 0x101 dword store at 0xf4). */
    byte joined; /* serialized as m_joined (BProperty at this+0xf6). Raw flag byte; cleared by the same 0x101 dword store at 0xf4. */
    byte arrested; /* serialized as m_arrested (BProperty at this+0xf7). Raw flag byte; cleared by the same 0x101 dword store at 0xf4. */
    byte dead; /* serialized as m_dead (BProperty at this+0xf8). Raw flag byte; Npc_Constructor 0x140292fa0 clears a word at 0xf8, covering this byte and tarkhan. */
    byte tarkhan; /* serialized as m_tarkhan (BProperty at this+0xf9). Raw flag byte; not in the string table after NPCVFTABLE, which is why the saved layout missed it. */
    undefined field15_0xfa[2]; /* Unidentified 2 bytes between the boolean block and m_nation. No read or write in Npc_Constructor 0x140292fa0, NPC_Destructor 0x1401a5fc0 or Npc_RegisterProperties 0x14023fbd0. */
    int nation; /* serialized as m_nation (IProperty at this+0xfc). Npc_Constructor 0x140292fa0 stores the caller's nation argument here (or a random 0..n when 0), and the random female roll is conditional on it being 2. */
    byte female; /* serialized as m_female (BProperty at this+0x100). Raw flag byte; Npc_Constructor 0x140292fa0 derives it from the gender argument and the nation. */
    undefined field18_0x101[3]; /* Unidentified 3 bytes between m_female and m_age: only the single byte at 0x100 is written by Npc_Constructor 0x140292fa0 and read by the property at 0x100. */
    int age; /* serialized as m_age (IProperty at this+0x104). Npc_Constructor 0x140292fa0 clamps values below 1 to a random roll and stores the result here. */
    int archFear; /* serialized as m_arch_fear (IProperty at this+0x108); one of the eight archetype template values Npc_Constructor 0x140292fa0 copies from its trailing arguments. */
    int archGerat; /* serialized as m_arch_gerat (IProperty at this+0x10c); archetype template value. */
    int archRomani; /* serialized as m_arch_romani (IProperty at this+0x110); archetype template value. */
    int archFaith; /* serialized as m_arch_faith (IProperty at this+0x114); archetype template value. */
    int archRight; /* serialized as m_arch_right (IProperty at this+0x118); archetype template value. */
    int archForce; /* serialized as m_arch_force (IProperty at this+0x11c); archetype template value. */
    int archWealth; /* serialized as m_arch_wealth (IProperty at this+0x120); archetype template value. */
    int archKindness; /* serialized as m_arch_kindness (IProperty at this+0x124); archetype template value, the last of the eight. */
    int charFear; /* serialized as m_char_fear (IProperty at this+0x128); filled by Npc_RollAttitudeStats 0x140296530 from the matching archetype value. */
    int charGerat; /* serialized as m_char_gerat (IProperty at this+0x12c); filled by Npc_RollAttitudeStats 0x140296530. */
    int charRomani; /* serialized as m_char_romani (IProperty at this+0x130); filled by Npc_RollAttitudeStats 0x140296530. */
    int charFaith; /* serialized as m_char_faith (IProperty at this+0x134); filled by Npc_RollAttitudeStats 0x140296530. */
    int charRight; /* serialized as m_char_right (IProperty at this+0x138); filled by Npc_RollAttitudeStats 0x140296530. */
    int charForce; /* serialized as m_char_force (IProperty at this+0x13c); filled by Npc_RollAttitudeStats 0x140296530. */
    int charWealth; /* serialized as m_char_wealth (IProperty at this+0x140); filled by Npc_RollAttitudeStats 0x140296530. */
    int charKindness; /* serialized as m_char_kindness (IProperty at this+0x144); filled by Npc_RollAttitudeStats 0x140296530, which also cross-corrects it against the neighbouring stats. */
    byte charFearKnown; /* serialized as m_char_fear_known (BProperty at this+0x148). Raw flag byte, the first of eight consecutive 'known' flags. */
    byte charGeratKnown; /* serialized as m_char_gerat_known (BProperty at this+0x149). Raw flag byte. */
    byte charRomaniKnown; /* serialized as m_char_romani_known (BProperty at this+0x14a). Raw flag byte. */
    byte charFaithKnown; /* serialized as m_char_faith_known (BProperty at this+0x14b). Raw flag byte. */
    byte charRightKnown; /* serialized as m_char_right_known (BProperty at this+0x14c). Raw flag byte. */
    byte charForceKnown; /* serialized as m_char_force_known (BProperty at this+0x14d). Raw flag byte. */
    byte charWealthKnown; /* serialized as m_char_wealth_known (BProperty at this+0x14e). Raw flag byte. */
    byte charKindnessKnown; /* serialized as m_char_kindness_known (BProperty at this+0x14f); last registered property. */
    undefined field44_0x150[8]; /* Trailing 8 bytes of the 0x158 allocation. Bytes 0x150..0x153 are zeroed by Npc_Constructor 0x140292fa0 (qword store at 0x14c) but 0x154..0x157 are never touched, and no property is registered on this region, so no member boundary is evidenced. */
};

struct DLL<NPC> {
    struct DLL<NPC> *next;
    struct DLL<NPC> *prev;
    struct NPC *data;
};

typedef struct DLL<Sprite> DLL<Sprite>, *PDLL<Sprite>;

struct DLL<Sprite> {
    struct DLL<Sprite> *next;
    struct DLL<Sprite> *prev;
    struct Sprite *data;
};

typedef struct DLL<Vec2> DLL<Vec2>, *PDLL<Vec2>;

struct DLL<Vec2> {
    struct DLL<Vec2> *next;
    struct DLL<Vec2> *prev;
    struct Vec2 data;
};

typedef struct Effect Effect, *PEffect;

typedef struct EffectVFTABLE EffectVFTABLE, *PEffectVFTABLE;

struct EffectVFTABLE {
    pointer field0_0x0;
    pointer destructor?;
    pointer field2_0x10;
    pointer field3_0x18;
    pointer field4_0x20;
    pointer field5_0x28;
    pointer field6_0x30;
    pointer field7_0x38;
    pointer field8_0x40;
    pointer field9_0x48;
    pointer field10_0x50;
    pointer field11_0x58;
    pointer field12_0x60;
    pointer field13_0x68;
    pointer field14_0x70;
    pointer field15_0x78;
    pointer field16_0x80;
    pointer field17_0x88;
    pointer field18_0x90;
    pointer field19_0x98;
    pointer field20_0xa0;
    pointer field21_0xa8;
};

struct Effect {
    struct EffectVFTABLE *vfTable; /* RTTI .?AVEffect@@ (type descriptor 0x1403c3990); 22 slots, vtable 0x140356a08, slots installed by 0x1400870a0. Base is IShader (vtable 0x140356968, RTTI .?AVIShader@@): 0x1400871e0 restores that vtable last. IShader has no members other than the vptr, so there is no separate base field to nest (see notes). */
    void *owner; /* Renderer that owns this effect, Effect::Effect's 2nd argument (0x1400870a0). The effect appends itself to owner+0x1d8..0x1e8 (a std::vector<Effect*>); every Init resolves its blend state through this pointer (List_FindOrAppendNode80(owner,...)). */
    void *device; /* Device that creates buffers: vtable slot 3 is called as CreateBuffer(this,desc,out) from 0x140086fc0 and 0x140088460. Effect::Effect's 3rd argument (*puVar2 at the 0x1400848dc call site). */
    void *context; /* Immediate context: Map/Unmap/UpdateSubresource/IASetVertexBuffers/Draw are called on it from 0x140088700 (vtable slots 0x70,0x78,0x90,0x98,0xc0) and CreateBuffer from 0x140088340. Effect::Effect's 4th argument (*puVar1 at the 0x1400848dc call site). */
    void *batchSource; /* hypothesis: identity of the geometry source being staged. The emitters compare it with batchToken and re-select the technique when they differ (0x140089970, 0x14008a360, 0x14008b4d0). Initialised from Effect::Effect's 5th argument, which every shader constructor takes from renderer+0x190 (0x140084860 etc.). */
    undefined field_0x28[8]; /* Effect::Effect's 6th argument (renderer+0x198 at the call sites); no reader found in any Effect method decompiled (0x1400871e0, 0x140088340, 0x140088700, 0x140088830), so left raw. */
    undefined instanceBuffers[24]; /* std::vector of 0x18-byte instance-buffer records created per emitted instance by 0x140088460 (New(0x18), then device vtable slot 3). Released element-wise in 0x1400871e0. No datatype for the element yet, so the trio (begin/end/capacity) stays raw. */
    struct Technique *activeTechnique; /* Technique currently selected, i.e. one of the records in Effect.techniques. vtable slot 21 (0x140088920, Effect_SelectTechnique) releases the previous batch and caches the new pointer here, every Shader*::Init ends by calling that slot, and Effect_Release 0x140088340 passes it to Technique_ResetBindings 0x1400a07a0 before dropping the effect's bindings. */
    void *batchToken; /* hypothesis: handle of the batch being recorded. Checked for null before the upload in 0x140088700 and passed as a resource to context vtable slot 0x98; 0x140088340 compares it with batchSource to pick the upload size. Same initial value as batchSource. */
    void *instanceRecord; /* First element of instanceBuffers, cached by 0x140088460; its dword at +0 holds the record byte size, which 0x140088700 uses for the memcpy and UpdateSubresource. */
    int vertexCount; /* Vertices submitted per batch: 4 in Effect::Effect (0x1400870a0) and re-armed to 4 by 0x140089970 / 0x14008a360 / 0x14008aa70, 2 by ShaderClouds (0x14008b4d0). Passed to the device Draw call in 0x140088700. */
    uint stagedVertexCount; /* Vertices written into the current batch; incremented per record by every emitter and reset in 0x140088340 after the upload. Multiplied by the record stride to size the memcpy in 0x140088700. */
    undefined resources[24]; /* std::vector of GPU resources owned by the effect: constant buffers (New(0x68) in 0x140086fc0) and resource views (New(0x38) in 0x1400878b0). Released through vtable slot 1 in 0x1400871e0. */
    struct CVec<ShaderParamNew> params; /* 24-byte CVec<ShaderParamNew> triple. Effect_AddFloatParam 0x140087510, Effect_AddIntParam and Effect_SetInstanceMatrices 0x140088460 append New(0x20)/New(0x28) ShaderParam*New leaves here; Effect_BaseDestructor 0x1400871e0 destroys them through vtable slot 0. */
    struct CVec<Technique> techniques; /* The techniques this effect built. Effect_BuildTechnique 0x140087b50 appends every record Renderer_BuildTechnique 0x1400a0860 returns (8-byte stride, vec_realloc_insert at +0x98), and Effect_BaseDestructor 0x1400871e0 frees each record with its two lists. Recorded before as CVec<Property> 'properties'; refuted - the entries are 0x48-byte {renderer, VShader*, PShader*, two pointer lists} with no property member (Renderer_BuildTechnique's New(0x48) initialises exactly those nine qwords). */
    void *instanceData; /* Staging array for the vertices: every shader constructor caches its instance-data vector's begin() here (e.g. 0x1400894d0). 0x140088700 memcpys from it. */
    void *matrixParam; /* Matrix parameter created in 0x140088460 and used by 0x1400887f0 / 0x140088830 to push projectionMatrix to the GPU. */
    float projectionMatrix[16]; /* 4x4 matrix: written by 0x140088830 and 0x1400887f0, read back verbatim by 0x140088410 (vtable slot 18). Ends exactly at the 0x100 boundary proven by every New() immediate. */
};

typedef struct ShaderBackground ShaderBackground, *PShaderBackground;

struct ShaderBackground {
    struct Effect base; /* Parent proven by 0x1400894d0, which runs Effect::Effect (0x1400870a0) and then installs 0x140356b60 (RTTI .?AVShaderBackground@@). */
    struct CVec<InstanceRecord@ShaderBackground> instanceData; /* 24-byte CVec<InstanceRecord@ShaderBackground> triple (begin/end/capacityEnd); element size 0x24. Proven twice: ShaderBackground_EmitVerticesA 0x140089970 and ShaderBackground_EmitVerticesB 0x140089a80 index the begin pointer with `cursor * 0x24`, and the constructor's vector resize instantiation allocates count * 0x24. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "PsMain" of Shaders/Background.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089760. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x140089760); re-pointed from the game object at +0x160 by 0x140089970. */
    void *cbParam0; /* Parameter bound to the class constant buffer's float4 at +0x20 by Effect_AddVectorParamBound (0x140089760). */
    void *cbParam1; /* Parameter bound to the class constant buffer's float4 at +0x30 by Effect_AddVectorParamBound (0x140089760). */
    void *cbParam2; /* Parameter bound to the class constant buffer's float4 at +0x40 by Effect_AddVectorParamBound (0x140089760). */
    void *cbParam3; /* Parameter bound to the class constant buffer's float4 at +0x50 by Effect_AddVectorParamBound (0x140089760). */
    void *cbParam4; /* Parameter bound to the class constant buffer's float4 at +0x60 by Effect_AddVectorParamBound (0x140089760). */
    void *cbParam5; /* Parameter bound to the class constant buffer's float4 at +0x70 by Effect_AddVectorParamBound (0x140089760). */
    void *cbParam6; /* Parameter bound to the class constant buffer's float4 at +0x80 by Effect_AddVectorParamBound (0x140089760). */
    void *cbParam7; /* Parameter bound to the class constant buffer's float4 at +0x90 by Effect_AddVectorParamBound (0x140089760). */
    undefined field_0x168[8]; /* Never touched by the constructor, 0x140089760, 0x140089970, 0x140089a80 or the destructor, yet the allocation is New(0x170) at 0x140084860: a real member that no decompiled path writes (candidate: a flag byte plus alignment padding). */
};

typedef struct ShaderBloom ShaderBloom, *PShaderBloom;

struct ShaderBloom {
    struct Effect base; /* Parent proven by 0x140089d60, which runs Effect::Effect and then installs 0x140356c50 (RTTI .?AVShaderBloom@@). */
    struct CVec<InstanceRecord@ShaderBloom> instanceData; /* 24-byte CVec<InstanceRecord@ShaderBloom> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderBloom_EmitVerticesA 0x14008a360 and ShaderBloom_EmitVerticesB 0x14008a590 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsVert1; /* Technique for pixel entry "PsVert1" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_vert1"). */
    struct Technique *techniquePsHor1; /* Technique for pixel entry "PsHor1" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_hor1"). */
    struct Technique *techniquePsVert2; /* Technique for pixel entry "PsVert2" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_vert2"). */
    struct Technique *techniquePsHor2; /* Technique for pixel entry "PsHor2" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_hor2"). */
    struct Technique *techniquePsVert1O; /* Technique for pixel entry "PsVert1O" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_vert1_o"). */
    struct Technique *techniquePsHor1O; /* Technique for pixel entry "PsHor1O" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_hor1_o"). */
    struct Technique *techniquePsVert2O; /* Technique for pixel entry "PsVert2O" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_vert2_o"). */
    struct Technique *techniquePsHor2O; /* Technique for pixel entry "PsHor2O" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_hor2_o"). */
    struct Technique *techniquePsFinal; /* Technique for pixel entry "PsFinal" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_final"). */
    struct Technique *techniquePsNobloom; /* Technique for pixel entry "PsNobloom" of Shaders/Bloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140089ff0 (entry "ps_nobloom"). */
    void *texture0; /* Texture parameter for bind slot 0 from Effect_AddTextureParam (0x140089ff0). */
    void *texture1; /* Texture parameter for bind slot 1 from Effect_AddTextureParam (0x140089ff0). */
    void *texture2; /* Texture parameter for bind slot 2 from Effect_AddTextureParam (0x140089ff0). */
    void *texture3; /* Texture parameter for bind slot 3 from Effect_AddTextureParam (0x140089ff0). */
    void *texture4; /* Texture parameter for bind slot 4 from Effect_AddTextureParam (0x140089ff0). */
    void *cbParam0; /* Parameter bound to the class constant buffer's float4 at +0x20 by Effect_AddVectorParamBound (0x140089ff0). */
    undefined field_0x198[8]; /* Never touched by any decompiled ShaderBloom path; the allocation is New(0x1a0) at 0x1400848a9, so it is a real 8-byte member. */
};

typedef struct ShaderBlur ShaderBlur, *PShaderBlur;

struct ShaderBlur {
    struct Effect base; /* Parent proven by 0x14008a740, which runs Effect::Effect and then installs 0x140356db8 (RTTI .?AVShaderBlur@@). */
    struct CVec<InstanceRecord@ShaderBlur> instanceData; /* 24-byte CVec<InstanceRecord@ShaderBlur> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderBlur_EmitVerticesA 0x14008aa70 and ShaderBlur_EmitVerticesB 0x14008aca0 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsVert; /* Technique for pixel entry "PsVert" of Shaders/Blur.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008a8c0 (entry "ps_vert"). */
    struct Technique *techniquePsHor; /* Technique for pixel entry "PsHor" of Shaders/Blur.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008a8c0 (entry "ps_hor"). */
    void *texture0; /* Texture parameter, bind slot 0 (0x14008a8c0); re-pointed from the game object at +0x58 by 0x14008aa70. */
    void *cbParam0; /* Parameter bound to the class constant buffer's float4 at +0x20 by Effect_AddVectorParamBound (0x14008a8c0). */
    undefined field_0x138[8]; /* Never touched by any decompiled ShaderBlur path; the allocation is New(0x140) at 0x1400848f2, so it is a real 8-byte member. */
};

typedef struct ShaderClouds ShaderClouds, *PShaderClouds;

struct ShaderClouds {
    struct Effect base; /* Parent proven by 0x14008b010, which runs Effect::Effect and then installs 0x140356ea0 (RTTI .?AVShaderClouds@@). */
    struct CVec<InstanceRecord@ShaderClouds> instanceData; /* 24-byte CVec<InstanceRecord@ShaderClouds> triple (begin/end/capacityEnd); element size 0x2c. Proven twice: ShaderClouds_EmitVerticesA 0x14008b630 and ShaderClouds_EmitVerticesB 0x14008b820 index the begin pointer with `cursor * 0x2c`, and the constructor's vector resize instantiation allocates count * 0x2c. */
    struct Technique *selectedTechnique; /* Technique the emitters switched to. 0x14008b010 clears it, 0x14008b4d0 and 0x14008b820 store Effect.activeTechnique here before calling vtable slot 21; unlike the other shaders, ShaderClouds does not use it for its primary technique. */
    struct Technique *techniquePsMainCloud; /* Technique for pixel entry "PsMainCloud" of Shaders/Clouds.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008b260. */
    struct Technique *techniquePsMainVis; /* Technique for pixel entry "PsMainVis" of Shaders/Clouds.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008b260. */
    struct Technique *techniquePsMainMask; /* Technique for pixel entry "PsMainMask" of Shaders/Clouds.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008b260. */
    struct Technique *techniquePsMainAdd; /* Technique for pixel entry "PsMainAdd" of Shaders/Clouds.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008b260. */
    struct Technique *techniquePsMainSimple; /* Technique for pixel entry "PsMainSimple" of Shaders/Clouds.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008b260. */
    struct Technique *techniquePsMainDiffuse; /* Technique for pixel entry "PsMainDiffuse" of Shaders/Clouds.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008b260. */
    void *textureArray0; /* Texture-array parameter, bind slot 0 (Effect_AddTextureArrayParam in 0x14008b260); the array fed by Property_SetReferenceList in 0x14008b820. */
    void *texture0; /* Texture parameter, bind slot 0x20 (Effect_AddTextureParam(effect,0x20,2) in 0x14008b260). */
    void *cbParam0; /* Parameter bound to the class constant buffer's float4 at +0x20 by Effect_AddVectorParamBound (0x14008b260). */
    undefined field_0x168[8]; /* Never touched by any decompiled ShaderClouds path; the allocation is New(0x170) at 0x1400849cd, so it is a real 8-byte member. */
};

typedef struct ShaderColor ShaderColor, *PShaderColor;

struct ShaderColor {
    struct Effect base; /* Parent proven by ShaderColor_Constructor 0x14008bbf0, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140356fd8 (RTTI .?AVShaderColor@@, type descriptor 0x1403c3c48). */
    struct CVec<InstanceRecord@ShaderColor> instanceData; /* 24-byte CVec<InstanceRecord@ShaderColor> triple (begin/end/capacityEnd); element size 0x18. Proven twice: ShaderColor_EmitVerticesA 0x14008bfa0 and ShaderColor_EmitVerticesB 0x14008c300 index the begin pointer with `cursor * 0x18`, and the constructor's vector resize instantiation allocates count * 0x18. */
    struct Technique *techniquePsColorize; /* Technique for pixel entry "ps_colorize" of Shaders/Color.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008bdf0. */
    struct Technique *techniquePsMask; /* Technique for pixel entry "ps_mask" of Shaders/Color.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008bdf0. */
    undefined field_0x128[8]; /* Never touched by the constructor, 0x14008bdf0, 0x14008bfa0 or 0x14008c300; the allocation immediate 0x140 proves it is a real member. Probably the same padding slot every class in this family carries, but no access was found. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x14008bdf0; 0x14008bfa0 re-points it with Property_SetReferenceList. */
    void *cbParam0; /* Vector parameter bound to the constant buffer's float4 at +0x20 (ConstantBuffer<UCBConstants@ShaderColor>, vtable 0x1403570b0, New(0x38) in 0x14008bdf0) by Effect_AddVectorParamBound. */
};

typedef struct ShaderDefault ShaderDefault, *PShaderDefault;

struct ShaderDefault {
    struct Effect base; /* Parent proven by ShaderDefault_Constructor 0x14008c770, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x1403570c8 (RTTI .?AVShaderDefault@@, type descriptor 0x1403c3cb8). */
    struct CVec<InstanceRecord@ShaderDefault> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDefault> triple (begin/end/capacityEnd); element size 0x28. Proven twice: ShaderDefault_EmitVerticesA 0x14008ce70 and ShaderDefault_EmitVerticesB 0x14008d070 index the begin pointer with `cursor * 0x28`, and the constructor's vector resize instantiation allocates count * 0x28. */
    bool flag118; /* Cleared by the constructor (MOV byte [R+0x118],0 at 0x14008c878) and written by vtable slot 14 (ShaderDefault_SetFlag118 0x14008d290); 0x14008ce70 uses it to choose between the plain and the no-texture/line technique pairs. Its purpose is not established. */
    undefined field_0x119[3]; /* Padding between the flag byte and the float that follows; no access was found. */
    float orthoWidth; /* Written by the constructor from the first float argument (MOVSS [RSI+0x11c],XMM0 at 0x14008c7ca) and read by 0x14008c9c0 as the width argument of vtable slot 17 (Effect_SetProjectionMatrix) and of Matrix4x4_OrthoOffCenter, so it is the ortho extent of the full-screen pass. */
    float orthoHeight; /* Written by the constructor from the second float argument (MOVSS [RSI+0x120],XMM1 at 0x14008c7d8); the height counterpart of orthoWidth. */
    undefined field_0x124[12]; /* Never touched by the constructor, 0x14008c9c0, 0x14008ce70 or 0x14008d070. Sixteen-byte alignment padding ahead of the matrix member. */
    float projectionMatrix[16]; /* Local 4x4 built by 0x14008c9c0 (Matrix4x4_Scale, Matrix4x4_TranslationY by orthoHeight, Matrix4x4_OrthoOffCenter over [0,orthoWidth]) and pushed into Effect.matrixParam with Property_SetFloat16; the decompiler's 64-byte matrix is exactly this member. */
    int variant; /* Read as (int) by 0x14008ce70, which compares it with 1 to pick the plain technique set (ps_modulate / ps_modulate_point / ps_add) or the "2" set (ps_modulate2 / ps_modulate_point2 / ps_add2). 0x14008c9c0 stores 1 here at the end of Init, i.e. the plain set is the default. Name is a description, not the game's own. */
    undefined field_0x174[4]; /* Upper half of the qword that holds variant: only the low dword is ever read (as (int) by 0x14008ce70) or written; no separate access to these four bytes was found. */
    struct Technique *techniquePsModulate; /* Technique for pixel entry "ps_modulate" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsModulatePoint; /* Technique for pixel entry "ps_modulate_point" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsAdd; /* Technique for pixel entry "ps_add" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsNoTex; /* Technique for pixel entry "ps_no_tex" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsLine; /* Technique for pixel entry "ps_line" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsModulate2; /* Technique for pixel entry "ps_modulate2" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsModulatePoint2; /* Technique for pixel entry "ps_modulate_point2" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsAdd2; /* Technique for pixel entry "ps_add2" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsNoTex2; /* Technique for pixel entry "ps_no_tex2" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    struct Technique *techniquePsLine2; /* Technique for pixel entry "ps_line2" of Shaders/Default.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008c9c0. */
    bool flag1c8; /* Cleared by the constructor (MOV byte [RSI+0x1c8],0 at 0x14008c87f) and read as a char by 0x14008ce70, where it selects the second column of the technique matrix. Purpose not established. */
    undefined field_0x1c9[7]; /* Padding that aligns the texture-array slot to a qword; no access was found. The emitter reads the flag byte through the qword index param_1[0x39], which is why this region is never touched on its own. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x14008c9c0; 0x14008c9c0 also passes a second selection to Property_AddToSelectionVectors, and 0x14008ce70 re-points it via Property_SetReferenceList. */
    undefined field_0x1d8[8]; /* Never touched by the constructor, 0x14008c9c0, 0x14008ce70 or 0x14008d070; New(0x1e0) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderDeferringClose ShaderDeferringClose, *PShaderDeferringClose;

struct ShaderDeferringClose {
    struct Effect base; /* Parent proven by ShaderDeferringClose_Constructor 0x14008d460, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357220 (RTTI .?AVShaderDeferringClose@@, type descriptor 0x1403c3ce0). */
    struct CVec<InstanceRecord@ShaderDeferringClose> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDeferringClose> triple (begin/end/capacityEnd); element size 0x34. Proven twice: ShaderDeferringClose_EmitVerticesA 0x14008d880 and ShaderDeferringClose_EmitVerticesB 0x14008da50 index the begin pointer with `cursor * 0x34`, and the constructor's vector resize instantiation allocates count * 0x34. */
    struct Technique *techniquePsMainClose; /* Technique for pixel entry "ps_main_close" of Shaders/DeferringClose.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008d6e0. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x14008d6e0; 0x14008d880 re-points it and 0x14008d6e0 also registers it with Property_AddToSelectionVectors. */
    void *cbParam0; /* Vector parameter bound to the constant buffer's float4 at +0x20 (ConstantBuffer<UCBConstants@ShaderDeferringClose>, vtable 0x1403572f8, New(0x40) in 0x14008d6e0) by Effect_AddVectorParamBound. */
    void *vectorParam0; /* Unbound vector parameter (Effect_AddVectorParam, which allocates a ShaderParamVectorNew with no constant-buffer binding) created by 0x14008d6e0; 0x14008da50 reads its value object. */
    void *cbParam1; /* Scalar parameter bound to the constant buffer at +0x30 by Effect_AddFloatParamBound in 0x14008d6e0. */
};

typedef struct ShaderDeferringCloseAndPrebloom ShaderDeferringCloseAndPrebloom, *PShaderDeferringCloseAndPrebloom;

typedef struct CReObject CReObject, *PCReObject;

struct CReObject {
    void *device; /* ID3D11Device. CReObject_Constructor 0x140088950 stores its only argument here (CSGlitch_Constructor 0x140081a40 passes the device it received), and CReObject_Create 0x140088a50 then calls CreateBuffer, CreateUnorderedAccessView and CreateShaderResourceView through this pointer as an ID3D11Device (vtable slots +0x18, +0x38, +0x40 = 3, 7, 8). */
    void *buffer; /* ID3D11Buffer: first out-pointer of ID3D11Device::CreateBuffer in CReObject_Create 0x140088a50. Released by ~CReObject 0x140088970 through vtbl+0x10. */
    int kind; /* Buffer flavour, written by CReObject_Create from its second argument: 0 -> element size 0x10, 1 -> element size 4, 2 -> structured buffer with the caller's element size and MiscFlags 0x40. The constructor leaves it untouched, which is why 0x140088950 writes only +0, +8, +0x18 and +0x20. */
    int elementSize; /* Bytes per element, written by CReObject_Create: 0x10 (kind 0), 4 (kind 1) or the caller's 4th argument (kind 2); ByteWidth of the created buffer is elementCount * elementSize. */
    void *uav; /* ID3D11UnorderedAccessView: third out-pointer of CReObject_Create (device vtable +0x38 = CreateUnorderedAccessView, BindFlags 0x88 = SHADER_RESOURCE | UNORDERED_ACCESS for kind 2). Released by ~CReObject. */
    void *srv; /* ID3D11ShaderResourceView: fourth out-pointer of CReObject_Create (device vtable +0x40). Released by ~CReObject and bound as the compute-stage SRV by CSGlitch_UploadParams 0x140081bc0 (device-context vtable +0x220 = CSSetShaderResources, StartSlot 0, one view). */
};

struct ShaderDeferringCloseAndPrebloom {
    struct Effect base; /* Parent proven by 0x14008e290, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357310 (RTTI .?AVShaderDeferringCloseAndPrebloom@@, type descriptor 0x1403c3d70). */
    struct CVec<InstanceRecord@ShaderDeferringCloseAndPrebloom> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDeferringCloseAndPrebloom> triple (begin/end/capacityEnd); element size 0x50. Proven twice: ShaderDeferringCloseAndPrebloom_EmitVerticesA 0x14008ee80 and ShaderDeferringCloseAndPrebloom_EmitVerticesB 0x14008f570 index the begin pointer with `cursor * 0x50`, and the constructor's vector resize instantiation allocates count * 0x50. */
    undefined instanceDataAux[24]; /* Second std::vector, 16-byte records, resized to DAT_1403bd094 entries by 0x14008e290; 0x14008f1e0 and 0x14008f8e0 write four floats per record through its begin pointer. A second vertex staging set used by the Aux emitters. */
    undefined instanceDataAux2[24]; /* Third std::vector, 64-byte records, resized to DAT_1403bd094/3 entries by 0x14008e290 and re-sized again by 0x14008e900. Step 0x40 confirmed twice (VectorStride64_Reallocate and the >>6 in 0x14008e900). */
    struct CReObject instanceBuffer; /* GPU staging buffer for the per-instance vertex records. CReObject_Constructor 0x140088950 builds it in place here in 0x14008e290 and 0x14008e900 calls CReObject_Create(+0x148, elementCount>>6, 2, ...) - 64-byte elements, the same stride instanceDataAux2 holds. Formerly named resourceView; the type is a buffer plus its SRV/UAV, not a view. */
    struct Technique *techniquePsMainClose; /* Technique for pixel entry "ps_main_close" of Shaders/DeferringCloseAndPrebloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008e900. */
    struct Technique *techniquePsMainCloseOutline; /* Technique for pixel entry "ps_main_close" of Shaders/DeferringCloseAndPrebloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008e900. Same pixel entry as 0x170 but paired with vertex entry "vs_main_o"; 0x14008fc10 selects it when the caller's texture matches the one recorded at 0x178. */
    struct Technique *techniquePsMainEarthcut; /* Technique for pixel entry "ps_main_earthcut" of Shaders/DeferringCloseAndPrebloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008e900. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x14008e900; 0x14008f1e0 re-points it with Property_SetReferenceList. */
    void *cbParamInt; /* Integer parameter bound to ConstantBuffer<UCBConstantsVertex@ShaderDeferringCloseAndPrebloom> (vtable 0x140357460, New(0x30) in 0x14008e900) at +0x20 by Effect_AddIntParam; 0x14008f1e0 writes 4 into it before each record batch through Property_SetInt. This is the count member 0x14008fc10 also updates. */
    void *floatParam0; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x14008e900. */
    void *cbParam0; /* Vector parameter bound to ConstantBuffer<UCBConstants@ShaderDeferringCloseAndPrebloom> (vtable 0x140357478, New(0x38)) at +0x20 by Effect_AddVectorParamBound. */
    void *floatParam1; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x14008e900. */
    void *vectorParam0; /* Unbound vector parameter (Effect_AddVectorParam) created by 0x14008e900. */
    void *floatParam2; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x14008e900. */
    void *floatParam3; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x14008e900. */
    void *floatParam4; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x14008e900, seeded with FLOAT_1403524d8 through Property_SetFloat. */
};

typedef struct ShaderDeferringFar ShaderDeferringFar, *PShaderDeferringFar;

struct ShaderDeferringFar {
    struct Effect base; /* Parent proven by ShaderDeferringFar_Constructor 0x14008fcb0, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357490 (RTTI .?AVShaderDeferringFar@@, type descriptor 0x1403c3e58). */
    struct CVec<InstanceRecord@ShaderDeferringFar> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDeferringFar> triple (begin/end/capacityEnd); element size 0x34. Proven twice: ShaderDeferringFar_EmitVerticesA 0x14008fe60 and ShaderDeferringFar_EmitVerticesB 0x140090040 index the begin pointer with `cursor * 0x34`, and the constructor's vector resize instantiation allocates count * 0x34. */
    struct Technique *techniquePsMainFar; /* Technique for pixel entry "ps_main_far" of Shaders/DeferringFar.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14008fd90. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x14008fd90; 0x14008fe60 re-points it. */
    void *vectorParam0; /* Unbound vector parameter (Effect_AddVectorParam) created by 0x14008fd90; 0x140090040 reads its value object. The class has no constant buffer of its own, so nothing here is bound. */
};

typedef struct ShaderDeferringFarPrerendered ShaderDeferringFarPrerendered, *PShaderDeferringFarPrerendered;

struct ShaderDeferringFarPrerendered {
    struct Effect base; /* Parent proven by 0x140090230, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357568 (RTTI .?AVShaderDeferringFarPrerendered@@, type descriptor 0x1403c3e88). */
    struct CVec<InstanceRecord@ShaderDeferringFarPrerendered> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDeferringFarPrerendered> triple (begin/end/capacityEnd); element size 0x18. Proven twice: ShaderDeferringFarPrerendered_EmitVerticesA 0x140090b60 and ShaderDeferringFarPrerendered_EmitVerticesB 0x140090de0 index the begin pointer with `cursor * 0x18`, and the constructor's vector resize instantiation allocates count * 0x18. */
    struct Technique *techniquePsMainFar1; /* Technique for pixel entry "ps_main_far_1" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainFar2; /* Technique for pixel entry "ps_main_far_2" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainFar3; /* Technique for pixel entry "ps_main_far_3" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainFar4; /* Technique for pixel entry "ps_main_far_4" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainFar5; /* Technique for pixel entry "ps_main_far_5" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainDepth1; /* Technique for pixel entry "ps_main_depth_1" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainDepth2; /* Technique for pixel entry "ps_main_depth_2" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainDepth3; /* Technique for pixel entry "ps_main_depth_3" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainDepth4; /* Technique for pixel entry "ps_main_depth_4" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainDepth5; /* Technique for pixel entry "ps_main_depth_5" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    struct Technique *techniquePsMainFarStepness; /* Technique for pixel entry "ps_main_far_stepness" of Shaders/DeferringFarPrerendered.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400905b0. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x1400905b0). */
    void *textureVector0; /* Texture-vector parameter, slot 1 (Effect_AddTextureVectorParam(effect,1,2) in 0x1400905b0). */
    void *cbVertex0; /* Vector parameter bound to ConstantBuffer<UCBConstantsVertex@ShaderDeferringFarPrerendered> (vtable 0x140357740, New(0x98)) at +0x20 by Effect_AddVectorParamBound. */
    void *cbVertex1; /* Shader_AddParam(effect, buffer+0x30, 3) in 0x1400905b0: three consecutive floats of the vertex constant buffer from +0x30. */
    void *cbVertex2; /* Shader_AddParam(effect, buffer+0xb0, 3) in 0x1400905b0: three floats from +0xb0 of the vertex constant buffer. */
    void *cbParam0; /* Vector parameter bound to ConstantBuffer<UCBConstants@ShaderDeferringFarPrerendered> (vtable 0x140357758, New(0x200)) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam1; /* Shader_AddParam(effect, buffer+0x30, 8) in 0x1400905b0: eight floats from +0x30. */
    void *cbParam2; /* Shader_AddParam(effect, buffer+0xb0, 8) in 0x1400905b0: eight floats from +0xb0. */
    void *cbParam3; /* Shader_AddParam(effect, buffer+0x130, 8) in 0x1400905b0: eight floats from +0x130. */
    void *cbParam4; /* Vector parameter bound to the constant buffer at +0x1b0 by Effect_AddVectorParamBound. */
    void *cbParam5; /* Vector parameter bound to the constant buffer at +0x1c0 by Effect_AddVectorParamBound. */
    void *cbParam6; /* Vector parameter bound to the constant buffer at +0x1d0 by Effect_AddVectorParamBound. */
    void *cbParam7; /* Vector parameter bound to the constant buffer at +0x1e0 by Effect_AddVectorParamBound. */
    void *cbParamInt; /* Integer parameter bound to the constant buffer at +0x1f0 by Effect_AddIntParam. */
    void *cbShading0; /* Shader_AddParam(effect, buffer+0x20, 5) in 0x1400905b0, where buffer is ConstantBuffer<UCBShading@ShaderDeferringFarPrerendered> (vtable 0x140357770, New(0x78), upload size 0x50): five floats from +0x20. */
    undefined field_0x1e8[8]; /* Never touched by the constructor, 0x1400905b0, 0x140090b60 or 0x140090de0; New(0x1f0) proves it is a member. This is the trailing slot every class in this family carries. */
};

typedef struct ShaderDeferringFarStepness ShaderDeferringFarStepness, *PShaderDeferringFarStepness;

struct ShaderDeferringFarStepness {
    struct Effect base; /* Parent proven by 0x140091190, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357788 (RTTI .?AVShaderDeferringFarStepness@@, type descriptor 0x1403c3fe8). */
    struct CVec<InstanceRecord@ShaderDeferringFarStepness> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDeferringFarStepness> triple (begin/end/capacityEnd); element size 0x38. Proven twice: ShaderDeferringFarStepness_EmitVerticesA 0x140091530 and ShaderDeferringFarStepness_EmitVerticesB 0x140091740 index the begin pointer with `cursor * 0x38`, and the constructor's vector resize instantiation allocates count * 0x38. */
    struct Technique *techniquePsMainFarStepness; /* Technique for pixel entry "ps_main_far_stepness" of Shaders/DeferringFarStepness.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140091390. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x140091390; 0x140091530 re-points it. */
    void *cbParam0; /* Vector parameter bound to ConstantBuffer<UCBConstants@ShaderDeferringFarStepness> (vtable 0x140357858, New(0x38)) at +0x20 by Effect_AddVectorParamBound. */
    void *vectorParam0; /* Unbound vector parameter (Effect_AddVectorParam) created by 0x140091390. */
    void *floatParam0; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x140091390. */
};

typedef struct ShaderDeferringMid ShaderDeferringMid, *PShaderDeferringMid;

struct ShaderDeferringMid {
    struct Effect base; /* Parent proven by ShaderDeferringMid_Constructor 0x140091b10, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357870 (RTTI .?AVShaderDeferringMid@@, type descriptor 0x1403c4078). */
    struct CVec<InstanceRecord@ShaderDeferringMid> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDeferringMid> triple (begin/end/capacityEnd); element size 0x4c. Proven twice: ShaderDeferringMid_EmitVerticesA 0x140091d90 and ShaderDeferringMid_EmitVerticesB 0x140092010 index the begin pointer with `cursor * 0x4c`, and the constructor's vector resize instantiation allocates count * 0x4c. */
    struct Technique *techniquePsMainMid; /* Technique for pixel entry "ps_main_mid" of Shaders/DeferringMid.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140091cb0. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x140091cb0; 0x140091d90 re-points it. */
    void *floatParam0; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x140091cb0. */
    void *vectorParam0; /* Unbound vector parameter (Effect_AddVectorParam) created by 0x140091cb0. */
    undefined field_0x138[8]; /* Never touched by the constructor, 0x140091cb0, 0x140091d90 or 0x140092010; New(0x140) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderDeferringSubscreen ShaderDeferringSubscreen, *PShaderDeferringSubscreen;

struct ShaderDeferringSubscreen {
    struct Effect base; /* Parent proven by 0x140092280, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357948 (RTTI .?AVShaderDeferringSubscreen@@, type descriptor 0x1403c4098). */
    struct CVec<InstanceRecord@ShaderDeferringSubscreen> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDeferringSubscreen> triple (begin/end/capacityEnd); element size 0x24. Proven twice: ShaderDeferringSubscreen_EmitVerticesA 0x140092580 and ShaderDeferringSubscreen_EmitVerticesB 0x1400926a0 index the begin pointer with `cursor * 0x24`, and the constructor's vector resize instantiation allocates count * 0x24. */
    struct Technique *techniquePsMainSubscreen; /* Technique for pixel entry "ps_main_subscreen" of Shaders/DeferringSubscreen.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140092400. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x140092400) - the only single-texture parameter in the Deferring family. */
    void *cbParam0; /* Scalar parameter bound to ConstantBuffer<UCBConstants@ShaderDeferringSubscreen> (vtable 0x140357a30, New(0x30)) at +0x20 by Effect_AddFloatParamBound. */
};

typedef struct ShaderDepth ShaderDepth, *PShaderDepth;

struct ShaderDepth {
    struct Effect base; /* Parent proven by ShaderDepth_Constructor 0x1400927d0, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357a48 (RTTI .?AVShaderDepth@@, type descriptor 0x1403c4120). */
    struct CVec<InstanceRecord@ShaderDepth> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDepth> triple (begin/end/capacityEnd); element size 0x28. Proven twice: ShaderDepth_EmitVerticesA 0x140092a80 and ShaderDepth_EmitVerticesB 0x140092c30 index the begin pointer with `cursor * 0x28`, and the constructor's vector resize instantiation allocates count * 0x28. */
    bool flag118; /* Cleared by the constructor (MOV byte [RBX+0x118],0 at 0x140092848); vtable slot 14 is ShaderDefault_SetFlag118 0x14008d290, the same setter ShaderDefault uses. */
    undefined field_0x119[3]; /* Padding between the flag byte and the float that follows; no access was found. */
    float orthoWidth; /* Read as a float by 0x1400928b0 (MOVSS XMM2,[RDI+0x11c] at 0x1400929f9) and fed to Matrix4x4_OrthoOffCenter. Unlike ShaderDefault no writer of this field was found - not the constructor, not Init, not slot 14 - so the value is set outside the decompiled paths. */
    float orthoHeight; /* Read as a float by 0x1400928b0 (MOVSS XMM0,[RDI+0x120] at 0x1400929ec, CVTTSS2SI at 0x1400929ca) and used for Matrix4x4_TranslationY and the ortho height; no writer found. */
    undefined field_0x124[12]; /* Never touched by the constructor, 0x1400928b0, 0x140092a80 or 0x140092c30. Alignment padding ahead of the matrix member, exactly as in ShaderDefault. */
    float projectionMatrix[16]; /* Local 4x4 built by 0x1400928b0 (Matrix4x4_Scale, Matrix4x4_TranslationY by orthoHeight, Matrix4x4_OrthoOffCenter over [0,orthoWidth]) and pushed into Effect.matrixParam with Property_SetFloat16. */
    struct Technique *techniquePsDefaultModulate; /* Technique for pixel entry "PS_DEFAULT_MODULATE" of Shaders/Depth.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400928b0. */
    struct Technique *techniquePsDefaultAdd; /* Technique for pixel entry "PS_DEFAULT_ADD" of Shaders/Depth.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400928b0. */
    struct Technique *techniquePsDefaultNoTex; /* Technique for pixel entry "PS_DEFAULT_NO_TEX" of Shaders/Depth.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400928b0. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x1400928b0; 0x140092a80 re-points it. */
};

typedef struct ShaderDithering ShaderDithering, *PShaderDithering;

struct ShaderDithering {
    struct Effect base; /* Parent proven by ShaderDithering_Constructor 0x140092de0, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357b48 (RTTI .?AVShaderDithering@@, type descriptor 0x1403c4158). */
    struct CVec<InstanceRecord@ShaderDithering> instanceData; /* 24-byte CVec<InstanceRecord@ShaderDithering> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderDithering_EmitVerticesA 0x1400937b0 and ShaderDithering_EmitVerticesB 0x1400939e0 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "ps_main" of Shaders/Dithering.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140093170. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x140093170). */
    void *texture1; /* Texture parameter, bind slot 1, seeded with Media/Tex/Additional/bluenoise.png through URTexture_EnsureCreated + Property_SetReferenceAt in 0x140093170. */
    void *cbParam0; /* Vector parameter bound to ConstantBuffer<UCBConstants@ShaderDithering> (vtable 0x140357c98, New(0x60), upload size 0x40) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam1; /* Scalar parameter bound to the constant buffer at +0x30 by Effect_AddFloatParamBound; seeded with 1.0f. */
    void *cbParam2; /* Scalar parameter bound to the constant buffer at +0x34 by Effect_AddFloatParamBound; seeded with 0.0f. */
    void *cbDitherParamMult; /* Scalar parameter bound to the constant buffer at +0x38. 0x140093170 registers it as "SPDitherParamMult" (s_pSPDitherParamMult_140357c08) through the functor PTR_FuncImpl_SetFloat148_CopyMove, so both the name and the slot are evidenced. */
    void *cbDitherParamMult2; /* Scalar parameter bound to the constant buffer at +0x3c, registered right after SPDitherParamMult as "SPDitherParamMult2" (s_pSPDitherParamMult2_140357c20) with PTR_FuncImpl_Field150_CopyMove. */
    void *cbDitherParamSub; /* Scalar parameter bound to the constant buffer at +0x40, registered as "SPDitherParamSub" (s_pSPDitherParamSub_140357c38) with PTR_FuncImpl_SetFloat158_CopyMove. */
    void *cbParam3; /* Scalar parameter bound to the constant buffer at +0x44 by Effect_AddFloatParamBound; seeded with 0.0f. No property name is registered for it. */
    void *cbBrightnessPow; /* Scalar parameter bound to the constant buffer at +0x48, registered as "SPBrightnessPow" (s_pSPBrightnessPow_140357c50) with PTR_FuncImpl_SetFloat168_CopyMove. */
    void *cbParamInt; /* Integer parameter bound to the constant buffer at +0x50 by Effect_AddIntParam. */
    void *cbParam4; /* Scalar parameter bound to the constant buffer at +0x4c by Effect_AddFloatParamBound - the last float of the 0x40-byte block. */
};

typedef struct ShaderGlitch ShaderGlitch, *PShaderGlitch;

typedef struct CSGlitch CSGlitch, *PCSGlitch;

typedef struct ComputeShader ComputeShader, *PComputeShader;

struct ComputeShader {
    void *vfTable; /* Table 0x140356668 with four slots: Compile 0x140081910, a shared empty stub 0x1403365ac twice, and the scalar deleting destructor 0x140081830. RTTI .?AVComputeShader@@, type descriptor 0x1403c3710; its class-hierarchy descriptor has a single entry, so the class has no base (unlike PShader). No ComputeShaderVFTABLE composite exists, so the member stays void *. */
    void *device; /* ID3D11Device: ComputeShader_Constructor 0x1400817e0 stores its 2nd argument here, and ComputeShader_Compile 0x140081910 creates the shader through vtbl+0x90 (CreateComputeShader). */
    void *deviceContext; /* ID3D11DeviceContext: ComputeShader_Constructor's 3rd argument (CSGlitch passes the context it received). Every use is a context method - Map/Unmap at +0x70/+0x78 in CSGlitch_UploadParams 0x140081bc0, Dispatch at +0x148 and CSSetShaderResources at +0x220 in ComputeShader_Dispatch 0x140081880. */
    void *computeShader; /* ID3D11ComputeShader: out-pointer of CreateComputeShader (device vtable +0x90) in ComputeShader_Compile 0x140081910; released by ComputeShader_Destructor 0x140081800 and bound through the context's CSSetShader (+0x228) by ComputeShader_Dispatch. */
};

struct CSGlitch {
    struct ComputeShader base; /* Parent proven twice: CSGlitch_Constructor 0x140081a40 calls ComputeShader_Constructor 0x1400817e0 before installing its own table, and CSGlitch_Destructor 0x140081b40 chains to ComputeShader_Destructor. RTTI .?AVCSGlitch@@, type descriptor 0x1403c3748, hierarchy descriptor with two entries. */
    float params[9]; /* Nine floats uploaded as one block: CSGlitch_UploadParams 0x140081bc0 maps the 0x30-byte buffer and copies +0x20..+0x40 into it in order. The constructor zeroes exactly these slots (four qwords at 0x20..0x38 plus the dword at 0x40). */
    undefined field_0x44[4]; /* Not written by CSGlitch_Constructor 0x140081a40 (its clear stops at the dword 0x40), not part of params and before the buffer pointer at 0x48. */
    void *paramBuffer; /* ID3D11Buffer for params: out-pointer of ID3D11Device::CreateBuffer in CSGlitch_Constructor 0x140081a40 (device vtable +0x18) with ByteWidth 0x30, Usage 2 (DYNAMIC), BindFlags 4 (CONSTANT_BUFFER), CPUAccessFlags 0x10000. Mapped by CSGlitch_UploadParams and bound through CSSetConstantBuffers (context +0x238). */
    struct CReObject reObject; /* Embedded staging buffer, constructed in place by CReObject_Constructor 0x140088950 (called at 0x140081a92 with the device) and filled by CReObject_Create 0x140088a50(reObject, 0xc00, 0, 0, 0, 0). Its 0x28 bytes run exactly to 0x78, which is where the embedding ShaderGlitch's technique block starts (0x118 + 0x78 = 0x190) - two independent embeddings agree on the 40-byte extent. */
};

struct ShaderGlitch {
    struct Effect base; /* Parent proven by ShaderGlitch_Constructor 0x140093d50, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357d90 (RTTI .?AVShaderGlitch@@, type descriptor 0x1403c4370). */
    struct CVec<InstanceRecord@ShaderGlitch> instanceData; /* 24-byte CVec<InstanceRecord@ShaderGlitch> triple (begin/end/capacityEnd); element size 0x3c. Proven twice: ShaderGlitch_EmitVerticesA 0x1400947a0 and ShaderGlitch_EmitVerticesB 0x140094960 index the begin pointer with `cursor * 0x3c`, and the constructor's vector resize instantiation allocates count * 0x3c. */
    struct CSGlitch computeGlitch; /* Embedded compute shader. CSGlitch_Constructor 0x140081a40 runs in place here from 0x140093d50; the class occupies 0x118..0x190, i.e. 120 bytes, which is where this class's technique block starts. The slot-15 emitter 0x140094780 uploads through it. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "ps_main" of Shaders/Glitch.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400942b0. */
    struct Technique *techniquePsGlitchAndPrebloom; /* Technique for pixel entry "ps_glitch_and_prebloom" of Shaders/Glitch.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400942b0. */
    struct Technique *techniquePsMainOptimized; /* Technique for pixel entry "ps_main_optimized" of Shaders/Glitch.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400942b0. */
    struct Technique *techniquePsGlitchAndPrebloomOptimized; /* Technique for pixel entry "ps_glitch_and_prebloom_optimized" of Shaders/Glitch.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400942b0. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x1400942b0). */
    void *cbParam0; /* Scalar parameter bound to ConstantBuffer<UCBConstants@ShaderGlitch> (vtable 0x140357ea8, New(0x38), upload size 0x10) at +0x20 by Effect_AddFloatParamBound. */
    void *cbParam1; /* Scalar parameter bound to the same buffer at +0x24 by Effect_AddFloatParamBound. */
    void *cbVertex0; /* Scalar parameter bound to ConstantBuffer<UCBConstantsVertex@ShaderGlitch> (vtable 0x140357ec0, New(0x40), upload size 0x20) at +0x20 by Effect_AddFloatParamBound. */
    void *cbVertex1; /* Scalar parameter bound to the vertex constant buffer at +0x24. */
    void *cbVertex2; /* Scalar parameter bound to the vertex constant buffer at +0x28. */
    void *cbVertex3; /* Scalar parameter bound to the vertex constant buffer at +0x2c. */
    void *cbVertex4; /* Scalar parameter bound to the vertex constant buffer at +0x30. */
    void *cbVertex5; /* Scalar parameter bound to the vertex constant buffer at +0x34 - the last float of the 0x20-byte block. */
    void *cbParam2; /* Scalar parameter bound to ConstantBuffer<UCBConstants@ShaderGlitch> at +0x28, the last of its three bound floats; sits after the vertex block because 0x1400942b0 creates it late. */
    void *cbShading0; /* Scalar parameter bound to ConstantBuffer<UCBShading@ShaderGlitch> (vtable 0x140357ed8, New(0x48), upload size 0x20) at +0x20 by Effect_AddFloatParamBound. */
    void *cbShading1; /* Scalar parameter bound to the shading constant buffer at +0x24. */
    void *cbShading2; /* Scalar parameter bound to the shading constant buffer at +0x28. */
    void *cbShading3; /* Scalar parameter bound to the shading constant buffer at +0x2c. */
    void *cbShading4; /* Scalar parameter bound to the shading constant buffer at +0x30. */
    void *cbShading5; /* Scalar parameter bound to the shading constant buffer at +0x34. */
    void *cbShading6; /* Scalar parameter bound to the shading constant buffer at +0x38. */
    void *cbShading7; /* Scalar parameter bound to the shading constant buffer at +0x3c. */
    void *cbShading8; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x1400942b0 while filling the shading block - unlike its neighbours it has no constant-buffer binding. */
    void *floatParam0; /* Unbound scalar parameter (Effect_AddFloatParam), seeded with DAT_1403546cc through Property_SetFloat in 0x1400942b0. */
    void *vectorParam0; /* Unbound vector parameter (Effect_AddVectorParam), seeded with FLOAT_ARRAY_140357ef0 through compareAndUpdateFloatArray_ in 0x1400942b0. */
    undefined field_0x258[8]; /* Never touched by the constructor, 0x1400942b0, 0x1400947a0, 0x140094960 or the slot-15 emitter 0x140094780; New(0x260) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderLighting ShaderLighting, *PShaderLighting;

struct ShaderLighting {
    struct Effect base; /* Parent proven by 0x140094b20 (DB symbol: ShaderGlitch_Constructor), which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140357f08 (RTTI .?AVShaderLighting@@, type descriptor 0x1403c4498). */
    struct CVec<InstanceRecord@ShaderLighting> instanceData; /* 24-byte CVec<InstanceRecord@ShaderLighting> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderLighting_EmitVerticesA 0x140094ff0 and ShaderLighting_EmitVerticesB 0x140095220 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsMainFar; /* Technique for pixel entry "ps_main_far" of Shaders/Lighting.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140094ce0. */
    struct Technique *techniquePsMainMid; /* Technique for pixel entry "ps_main_mid" of Shaders/Lighting.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140094ce0. */
    struct Technique *techniquePsMainClose; /* Technique for pixel entry "ps_main_close" of Shaders/Lighting.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140094ce0. */
    struct Technique *techniquePsMainMidUndeground; /* Technique for pixel entry "ps_main_mid_undeground" of Shaders/Lighting.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140094ce0. Entry name spelled as in the binary (sic). */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x140094ce0). */
    void *texture1; /* Texture parameter, bind slot 1 (0x140094ce0). */
    void *texture2; /* Texture parameter, bind slot 2 (0x140094ce0). */
    void *texture3; /* Texture parameter, bind slot 3 (0x140094ce0) - the class binds four textures, more than any other single-viewport shader in the family. */
    void *cbParam0; /* Vector parameter bound to ConstantBuffer<UCBConstants@ShaderLighting> (vtable 0x140357fe8, New(0x208), upload size 0x1e8) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam1; /* Shader_AddParam(effect, buffer+0x30, 8) in 0x140094ce0: eight floats from +0x30. */
    void *cbParam2; /* Shader_AddParam(effect, buffer+0xb0, 8) in 0x140094ce0: eight floats from +0xb0. */
    void *cbParam3; /* Shader_AddParam(effect, buffer+0x130, 8) in 0x140094ce0: eight floats from +0x130. */
    void *cbParam4; /* Vector parameter bound to the constant buffer at +0x1b0 by Effect_AddVectorParamBound. */
    void *cbParam5; /* Vector parameter bound to the constant buffer at +0x1c0 by Effect_AddVectorParamBound. */
    void *cbParam6; /* Vector parameter bound to the constant buffer at +0x1d0 by Effect_AddVectorParamBound. */
    void *cbParam7; /* Vector parameter bound to the constant buffer at +0x1e0 by Effect_AddVectorParamBound. */
    void *cbParam8; /* Vector parameter bound to the constant buffer at +0x1f0 by Effect_AddVectorParamBound. */
};

typedef struct ShaderLightingMap ShaderLightingMap, *PShaderLightingMap;

struct ShaderLightingMap {
    struct Effect base; /* Parent proven by 0x140095590 (DB symbol: ShaderLighting_Constructor), which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358000 (RTTI .?AVShaderLightingMap@@, type descriptor 0x1403c4508). */
    struct CVec<InstanceRecord@ShaderLightingMap> instanceData; /* 24-byte CVec<InstanceRecord@ShaderLightingMap> triple (begin/end/capacityEnd); element size 0x54. Proven twice: ShaderLightingMap_EmitVerticesA 0x140095b10 and ShaderLightingMap_EmitVerticesB 0x140095dc0 index the begin pointer with `cursor * 0x54`, and the constructor's vector resize instantiation allocates count * 0x54. */
    struct Technique *techniquePsMainMapStage1; /* Technique for pixel entry "ps_main_map_stage1" of Shaders/LightingMap.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140095810. */
    struct Technique *techniquePsMainMapStage2; /* Technique for pixel entry "ps_main_map_stage2" of Shaders/LightingMap.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140095810. */
    struct Technique *techniquePsMainMapStage3; /* Technique for pixel entry "ps_main_map_stage3" of Shaders/LightingMap.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140095810. */
    struct Technique *techniquePsMainMapStage45; /* Technique for pixel entry "ps_main_map_stage45" of Shaders/LightingMap.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140095810. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x140095810; 0x140095b10 re-points it. */
    void *texture0; /* Texture parameter, bind slot 0x20 (Effect_AddTextureParam(effect,0x20,2) in 0x140095810). */
    void *cbParam0; /* Vector parameter bound to ConstantBuffer<UCBConstants@ShaderLightingMap> (vtable 0x140358128, New(0x218), upload size 0x1f8) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam1; /* Shader_AddParam(effect, buffer+0x30, 8) in 0x140095810: eight floats from +0x30. */
    void *cbParam2; /* Shader_AddParam(effect, buffer+0xb0, 8) in 0x140095810: eight floats from +0xb0. */
    void *cbParam3; /* Shader_AddParam(effect, buffer+0x130, 8) in 0x140095810: eight floats from +0x130. */
    void *cbParam4; /* Vector parameter bound to the constant buffer at +0x1b0 by Effect_AddVectorParamBound. */
    void *cbParam5; /* Vector parameter bound to the constant buffer at +0x1c0 by Effect_AddVectorParamBound. */
    void *cbParam6; /* Vector parameter bound to the constant buffer at +0x1d0 by Effect_AddVectorParamBound. */
    void *cbParam7; /* Vector parameter bound to the constant buffer at +0x1e0 by Effect_AddVectorParamBound. */
    void *cbParam8; /* Vector parameter bound to the constant buffer at +0x1f0 by Effect_AddVectorParamBound. */
    void *cbParam9; /* Vector parameter bound to the constant buffer at +0x200 by Effect_AddVectorParamBound. */
    void *vectorParam0; /* Unbound vector parameter (Effect_AddVectorParam) created by 0x140095810 as the last member. */
};

typedef struct ShaderMapPostProcessing ShaderMapPostProcessing, *PShaderMapPostProcessing;

struct ShaderMapPostProcessing {
    struct Effect base; /* Parent proven by 0x140096060, which runs Effect::Effect and then installs 0x140358140 (RTTI .?AVShaderMapPostProcessing@@). Note that the constructor symbol named ShaderLightingMap_Constructor at 0x140096060 belongs to this class, and the one named ShaderMapPostProcessing_Constructor at 0x140096540 belongs to ShaderOutline. */
    struct CVec<InstanceRecord@ShaderMapPostProcessing> instanceData; /* 24-byte CVec<InstanceRecord@ShaderMapPostProcessing> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderMapPostProcessing_EmitVerticesA 0x140094ff0 and ShaderMapPostProcessing_EmitVerticesB 0x140095220 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "PsMain" of Shaders/MapPostProcessing.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400961e0. */
    struct Technique *techniquePsMainNoFishEye; /* Technique for pixel entry "PsMainNoFishEye" of Shaders/MapPostProcessing.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400961e0. */
    struct Technique *techniquePsFisheye; /* Technique for pixel entry "PsFisheye" of Shaders/MapPostProcessing.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x1400961e0. */
    undefined field_0x130[8]; /* Neither 0x140096060 nor 0x1400961e0 writes it, but it sits inside the technique block and the class is New(0x1a0) at 0x14008493b: a real 8-byte member, most likely a fourth technique slot. */
    void *texture0; /* Texture parameter, bind slot 0 (0x1400961e0). */
    void *texture1; /* Texture parameter, bind slot 1 (0x1400961e0). */
    void *cbParam0; /* Parameter bound to the class constant buffer's float4 at +0x20 by Effect_AddVectorParamBound (0x1400961e0). */
    void *cbParam1; /* Scalar parameter bound to the constant buffer at +0x30 by Effect_AddFloatParamBound; 0x1400961e0 seeds it with constant SCREENSHAKE. */
    void *cbParam2; /* Scalar parameter bound to the constant buffer at +0x34 by Effect_AddFloatParamBound; 0x1400961e0 seeds it with 0x14035466c. */
    void *cbParam3; /* Scalar parameter bound to the constant buffer at +0x38 by Effect_AddFloatParamBound; 0x1400961e0 seeds it with 1.0. */
    void *cbParam4; /* Scalar parameter bound to the constant buffer at +0x3c by Effect_AddFloatParamBound; 0x1400961e0 seeds it with 1.0. */
    void *cbParam5; /* Scalar parameter bound to the constant buffer at +0x40 by Effect_AddFloatParamBound; 0x1400961e0 seeds it with 1.0. */
    void *cbParam6; /* Scalar parameter bound to the constant buffer at +0x44 by Effect_AddFloatParamBound; 0x1400961e0 seeds it with 1.0. */
    void *cbParam7; /* Scalar parameter bound to the constant buffer at +0x48 by Effect_AddFloatParamBound; 0x1400961e0 seeds it with 1.0. */
    void *cbParam8; /* Scalar parameter bound to the constant buffer at +0x4c by Effect_AddFloatParamBound; 0x1400961e0 seeds it with 1.0. */
    void *cbParam9; /* Scalar parameter bound to the constant buffer at +0x50 by Effect_AddFloatParamBound; 0x1400961e0 seeds it with 0.0. */
    undefined field_0x198[8]; /* Never touched by any decompiled ShaderMapPostProcessing path; the allocation is New(0x1a0) at 0x14008493b, so it is a real 8-byte member. */
};

typedef struct ShaderOutline ShaderOutline, *PShaderOutline;

struct ShaderOutline {
    struct Effect base; /* Parent proven by 0x140096540 (DB symbol: ShaderMapPostProcessing_Constructor), which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358250 (RTTI .?AVShaderOutline@@, type descriptor 0x1403c4600). */
    struct CVec<InstanceRecord@ShaderOutline> instanceData; /* 24-byte CVec<InstanceRecord@ShaderOutline> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderOutline_EmitVerticesA 0x1400969d0 and ShaderOutline_EmitVerticesB 0x140096c40 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "ps_main" of Shaders/Outline.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140096760. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x140096760). */
    void *cbParam0; /* Scalar parameter bound to ConstantBuffer<UCBConstants@ShaderOutline> (vtable 0x140358310, New(0x30)) at +0x20 by Effect_AddFloatParamBound. */
    void *cbParam1; /* Scalar parameter bound to the same buffer at +0x24 by Effect_AddFloatParamBound. */
    void *cbParam2; /* Vector parameter bound to ConstantBuffer<UCBConstants2@ShaderOutline> (vtable 0x140358328, New(0x40)) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam3; /* Scalar parameter bound to the second buffer at +0x30 by Effect_AddFloatParamBound. */
    undefined field_0x148[8]; /* Never touched by the constructor, 0x140096760, 0x1400969d0 or 0x140096c40; New(0x150) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderPost ShaderPost, *PShaderPost;

struct ShaderPost {
    struct Effect base; /* Parent proven by 0x140096e40 (DB symbol: ShaderOutline_Constructor), which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358340 (RTTI .?AVShaderPost@@, type descriptor 0x1403c46c8). */
    struct CVec<InstanceRecord@ShaderPost> instanceData; /* 24-byte CVec<InstanceRecord@ShaderPost> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderPost_EmitVerticesA 0x1400937b0 and ShaderPost_EmitVerticesB 0x1400939e0 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsMainLamp; /* Technique for pixel entry "ps_main_lamp" of Shaders/Post.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140097000. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x140097000). */
    void *texture1; /* Texture parameter, bind slot 1 (0x140097000). */
    void *texture2; /* Texture parameter, bind slot 2 (0x140097000). */
    void *cbParam0; /* Vector parameter bound to ConstantBuffer<UCBConstants@ShaderPost> (vtable 0x140358410, New(0x58)) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam1; /* Vector parameter bound to the same buffer at +0x30 by Effect_AddVectorParamBound. */
    void *cbParam2; /* Vector parameter bound to the same buffer at +0x40 by Effect_AddVectorParamBound. */
};

typedef struct ShaderPrebloom ShaderPrebloom, *PShaderPrebloom;

struct ShaderPrebloom {
    struct Effect base; /* Parent proven by 0x1400971e0 (DB symbol: ShaderPost_Constructor), which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358428 (RTTI .?AVShaderPrebloom@@, type descriptor 0x1403c4738). */
    struct CVec<InstanceRecord@ShaderPrebloom> instanceData; /* 24-byte CVec<InstanceRecord@ShaderPrebloom> triple (begin/end/capacityEnd); element size 0x4c. Proven twice: ShaderPrebloom_EmitVerticesA 0x1400976e0 and ShaderPrebloom_EmitVerticesB 0x140097950 index the begin pointer with `cursor * 0x4c`, and the constructor's vector resize instantiation allocates count * 0x4c. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "ps_main" of Shaders/Prebloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140097360. */
    struct Technique *techniquePsLine; /* Technique for pixel entry "PS_LINE" of Shaders/Prebloom.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140097360. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x140097360; 0x1400976e0 re-points it. */
    void *floatParam0; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x140097360. */
    void *floatParam1; /* Unbound scalar parameter (Effect_AddFloatParam) created by 0x140097360 and seeded with FLOAT_1403524d8 through Property_SetFloat. */
    void *vectorParam0; /* Unbound vector parameter (Effect_AddVectorParam) created by 0x140097360. */
    void *cbParam0; /* Scalar parameter bound to ConstantBuffer<UCBConstants@ShaderPrebloom> (vtable 0x1403584f8, New(0x30)) at +0x20 by Effect_AddFloatParamBound. */
    void *cbParam1; /* Scalar parameter bound to the same buffer at +0x24 by Effect_AddFloatParamBound. */
    undefined field_0x158[8]; /* Never touched by the constructor, 0x140097360, 0x1400976e0, 0x140097950 or the slot-11 EmitQuad 0x1400975a0; New(0x160) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderPrebloomAndOutline ShaderPrebloomAndOutline, *PShaderPrebloomAndOutline;

struct ShaderPrebloomAndOutline {
    struct Effect base; /* Parent proven by ShaderPrebloomAndOutline_Constructor 0x140097bc0, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358510 (RTTI .?AVShaderPrebloomAndOutline@@, type descriptor 0x1403c47a8). */
    struct CVec<InstanceRecord@ShaderPrebloomAndOutline> instanceData; /* 24-byte CVec<InstanceRecord@ShaderPrebloomAndOutline> triple (begin/end/capacityEnd); element size 0x40. Proven twice: ShaderPrebloomAndOutline_EmitVerticesA 0x1400985c0 and ShaderPrebloomAndOutline_EmitVerticesB 0x140098970 index the begin pointer with `cursor * 0x40`, and the constructor's vector resize instantiation allocates count * 0x40. */
    void *cbVertex0; /* Scalar parameter bound to the class's second constant buffer ConstantBuffer<UCBConstants2@ShaderPrebloomAndOutline> (vtable 0, New(0x50)) at +0x28 by Effect_AddFloatParamBound (buffer+8). */
    void *cbVertex1; /* Scalar parameter bound to the vertex constant buffer at +0x44 by Effect_AddFloatParamBound. */
    float uvScaleX; /* Seeded with 1.0f by ShaderPrebloomAndOutline_Init 0x140097f40 (MOV dword [R+0x128],0x3f800000); 0x1400985c0 multiplies the source texture width by it before setting cbVertex0/1, so it scales the sample footprint. Name is descriptive. */
    float uvScaleY; /* Second 1.0f seed, the height counterpart; multiplied into the texture height by 0x1400985c0. */
    bool flag130; /* One of the three flags 0x1400985c0 combines to select a technique; "ShaderPrebloomAndOutline flags combination error" is logged for the impossible combination. Cleared by the constructor (MOV word [RCX+0x130],0 zeroes 0x130 and 0x131); setter ShaderPrebloomAndOutlineLOD_SetFlag130 0x140098d50 writes it as a byte. */
    bool flag131; /* Second selector flag, read by 0x1400985c0 and 0x140098970; setter ShaderPrebloomAndOutlineLOD_SetFlag131 0x140098d40. */
    bool flag132; /* Third selector flag, initialised to 1 by the constructor (MOV byte [RCX+0x132],1); setter ShaderPrebloomAndOutlineLOD_SetFlag132 0x140098d60. */
    undefined field_0x133[1]; /* Single padding byte between flag132 and the first float; never accessed. */
    float cbScaleA; /* Float read by 0x1400985c0 and passed to cbParam2 through Property_SetFloat when flag130 is clear; the constructor zeroes it together with cbScaleB (MOV qword [RCX+0x134],0). */
    float cbScaleB; /* The other float 0x1400985c0 can hand to cbParam2; setter ShaderPrebloomAndOutlineLOD_SetField138 0x140098d30 writes it as a dword. */
    undefined field_0x13c[4]; /* Never touched by the constructor, Init, EmitQuad or either vertex emitter; alignment padding between cbScaleB and the next parameter slot. */
    void *cbParam0; /* Scalar parameter bound to the class's first constant buffer ConstantBuffer<UCBConstants@ShaderPrebloomAndOutline> (vtable 0x1403586b0, New(0x30)) at +0x20 by Effect_AddFloatParamBound. */
    struct Technique *techniquePsPrebloomAndOutline; /* Technique "ps_prebloomAndOutline" built by Effect_BuildTechnique in ShaderPrebloomAndOutline_Init 0x140097f40: same PrebloomAndOutlineCommon_vs/PrebloomAndOutline_ps program, this member holds the technique-name variant. */
    struct Technique *techniquePsPrebloom; /* Technique "ps_prebloom" (same program). */
    struct Technique *techniquePsLine; /* Technique "PS_LINE" (same program). */
    struct Technique *techniquePsPrebloomLamp; /* Technique "ps_prebloomLamp" (same program). */
    struct Technique *techniquePsPrebloomOutlineLamp; /* Technique "ps_prebloomOutlineLamp" (same program). */
    struct Technique *techniquePsOutlineLamp; /* Technique "ps_outlineLamp" (same program). */
    struct Technique *techniquePsLamp; /* Technique "ps_lamp" (same program). */
    struct Technique *techniquePsSimple; /* Technique "ps_simple" (same program). */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2); the emitters re-point it with Property_SetReferenceList. */
    void *floatParam0; /* Unbound scalar parameter (Effect_AddFloatParam). */
    void *cbParam1; /* Vector parameter bound to the class's third constant buffer ConstantBuffer<UCBConstants3@ShaderPrebloomAndOutline> (vtable 0x1403586e0, New(0x40)) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam2; /* Scalar parameter bound to the shading constant buffer at +0x30; the emitters write cbScaleA/cbScaleB into it. */
    void *texture0; /* Texture parameter, bind slot 0x20 (Effect_AddTextureParam(effect,0x20,2)). */
    void *cbVertex2; /* Vector parameter bound to the vertex constant buffer at +0x20 by Effect_AddVectorParamBound. */
    void *cbVertex3; /* Vector parameter bound to the vertex constant buffer at +0x30. */
    void *floatParam1; /* Unbound scalar parameter (Effect_AddFloatParam), the last member the Init writes. */
    undefined field_0x1c8[8]; /* Never touched by the constructor, Init, EmitQuad or either vertex emitter; New(0x1d0) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderPrebloomAndOutlineLOD ShaderPrebloomAndOutlineLOD, *PShaderPrebloomAndOutlineLOD;

struct ShaderPrebloomAndOutlineLOD {
    struct Effect base; /* Parent proven by ShaderPrebloomAndOutlineLOD_Constructor 0x140098d70, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x1403586f8 (RTTI .?AVShaderPrebloomAndOutlineLOD@@, type descriptor 0x1403c48d0). */
    struct CVec<InstanceRecord@ShaderPrebloomAndOutlineLOD> instanceData; /* 24-byte CVec<InstanceRecord@ShaderPrebloomAndOutlineLOD> triple (begin/end/capacityEnd); element size 0x40. Proven twice: ShaderPrebloomAndOutlineLOD_EmitVerticesA 0x1400995c0 and ShaderPrebloomAndOutlineLOD_EmitVerticesB 0x140099970 index the begin pointer with `cursor * 0x40`, and the constructor's vector resize instantiation allocates count * 0x40. */
    void *cbVertex0; /* Scalar parameter bound to the class's second constant buffer ConstantBuffer<UCBConstants2@ShaderPrebloomAndOutlineLOD> (vtable 0, New(0x50)) at +0x28 by Effect_AddFloatParamBound (buffer+8). */
    void *cbVertex1; /* Scalar parameter bound to the vertex constant buffer at +0x44 by Effect_AddFloatParamBound. */
    float uvScaleX; /* Seeded with 1.0f by ShaderPrebloomAndOutlineLOD_Init 0x1400990b0 (MOV dword [R+0x128],0x3f800000); 0x1400985c0 multiplies the source texture width by it before setting cbVertex0/1, so it scales the sample footprint. Name is descriptive. */
    float uvScaleY; /* Second 1.0f seed, the height counterpart; multiplied into the texture height by 0x1400985c0. */
    bool flag130; /* One of the three flags 0x1400985c0 combines to select a technique; "ShaderPrebloomAndOutline flags combination error" is logged for the impossible combination. Cleared by the constructor (MOV word [RCX+0x130],0 zeroes 0x130 and 0x131); setter ShaderPrebloomAndOutlineLOD_SetFlag130 0x140098d50 writes it as a byte. */
    bool flag131; /* Second selector flag, read by 0x1400985c0 and 0x140098970; setter ShaderPrebloomAndOutlineLOD_SetFlag131 0x140098d40. */
    bool flag132; /* Third selector flag, initialised to 1 by the constructor (MOV byte [RCX+0x132],1); setter ShaderPrebloomAndOutlineLOD_SetFlag132 0x140098d60. */
    undefined field_0x133[1]; /* Single padding byte between flag132 and the first float; never accessed. */
    float cbScaleA; /* Float read by 0x1400985c0 and passed to cbParam2 through Property_SetFloat when flag130 is clear; the constructor zeroes it together with cbScaleB (MOV qword [RCX+0x134],0). */
    float cbScaleB; /* The other float 0x1400985c0 can hand to cbParam2; setter ShaderPrebloomAndOutlineLOD_SetField138 0x140098d30 writes it as a dword. */
    undefined field_0x13c[4]; /* Never touched by the constructor, Init, EmitQuad or either vertex emitter; alignment padding between cbScaleB and the next parameter slot. */
    void *cbParam0; /* Scalar parameter bound to the class's first constant buffer ConstantBuffer<UCBConstants@ShaderPrebloomAndOutlineLOD> (vtable 0x140358808, New(0x30)) at +0x20 by Effect_AddFloatParamBound. */
    struct Technique *techniquePsPrebloomAndOutline; /* Technique "ps_prebloomAndOutline" built by Effect_BuildTechnique in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0: same PrebloomAndOutlineCommon_vs/PrebloomAndOutline_ps program, this member holds the technique-name variant. */
    struct Technique *techniquePsPrebloom; /* Technique "ps_prebloom" (same program). */
    struct Technique *techniquePsLine; /* Technique "PS_LINE" (same program). */
    struct Technique *techniquePsPrebloomLamp; /* Technique "ps_prebloomLamp" (same program). */
    struct Technique *techniquePsPrebloomOutlineLamp; /* Technique "ps_prebloomOutlineLamp" (same program). */
    struct Technique *techniquePsOutlineLamp; /* Technique "ps_outlineLamp" (same program). */
    struct Technique *techniquePsLamp; /* Technique "ps_lamp" (same program). */
    struct Technique *techniquePsSimple; /* Technique "ps_simple" (same program). */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2); the emitters re-point it with Property_SetReferenceList. */
    void *floatParam0; /* Unbound scalar parameter (Effect_AddFloatParam). */
    void *cbParam1; /* Vector parameter bound to the class's third constant buffer ConstantBuffer<UCBConstants3@ShaderPrebloomAndOutlineLOD> (vtable 0x140358838, New(0x40)) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam2; /* Scalar parameter bound to the shading constant buffer at +0x30; the emitters write cbScaleA/cbScaleB into it. */
    void *texture0; /* Texture parameter, bind slot 0x20 (Effect_AddTextureParam(effect,0x20,2)). */
    void *cbVertex2; /* Vector parameter bound to the vertex constant buffer at +0x20 by Effect_AddVectorParamBound. */
    void *cbVertex3; /* Vector parameter bound to the vertex constant buffer at +0x30. */
    void *floatParam1; /* Unbound scalar parameter (Effect_AddFloatParam), the last member the Init writes. */
    undefined field_0x1c8[8]; /* Never touched by the constructor, Init, EmitQuad or either vertex emitter; New(0x1d0) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderRadialBlur ShaderRadialBlur, *PShaderRadialBlur;

struct ShaderRadialBlur {
    struct Effect base; /* Parent proven by 0x140099d30, which runs Effect::Effect and then installs 0x140358850 (RTTI .?AVShaderRadialBlur@@). */
    struct CVec<InstanceRecord@ShaderRadialBlur> instanceData; /* 24-byte CVec<InstanceRecord@ShaderRadialBlur> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderRadialBlur_EmitVerticesA 0x14008aa70 and ShaderRadialBlur_EmitVerticesB 0x14008aca0 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "PsMain" of Shaders/RadialBlur.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140099eb0. */
    struct Technique *techniquePsBokeh; /* Technique for pixel entry "PsBokeh" of Shaders/RadialBlur.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x140099eb0. */
    void *texture0; /* Texture parameter, bind slot 0 (0x140099eb0). */
    void *cbParam0; /* Parameter bound to the class constant buffer's float4 at +0x20 by Effect_AddVectorParamBound (0x140099eb0). */
    void *cbParam1; /* Scalar parameter bound to the constant buffer at +0x30 by Effect_AddFloatParamBound; 0x140099eb0 seeds it with DAT_140352798. */
    void *cbParam2; /* Scalar parameter bound to the constant buffer at +0x34 by Effect_AddFloatParamBound; 0x140099eb0 seeds it with 0x140358938 (0.1f). */
    void *cbParam3; /* Scalar parameter bound to the constant buffer at +0x38 by Effect_AddFloatParamBound; 0x140099eb0 seeds it with DAT_140354690. */
    void *cbParam4; /* Scalar parameter bound to the constant buffer at +0x3c by Effect_AddFloatParamBound; 0x140099eb0 seeds it with 0.0. */
    void *cbParam5; /* Scalar parameter bound to the constant buffer at +0x40 by Effect_AddFloatParamBound; 0x140099eb0 seeds it with 0.5. */
    void *cbParam6; /* Scalar parameter bound to the constant buffer at +0x44 by Effect_AddFloatParamBound; 0x140099eb0 seeds it with 0.5. */
    undefined field_0x168[8]; /* Never touched by any decompiled ShaderRadialBlur path; the allocation is New(0x170) at 0x140084984, so it is a real 8-byte member. */
};

typedef struct ShaderRainDrops ShaderRainDrops, *PShaderRainDrops;

struct ShaderRainDrops {
    struct Effect base; /* Parent proven by ShaderRainDrops_Constructor 0x14009a180, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358948 (RTTI .?AVShaderRainDrops@@, type descriptor 0x1403c4a88). */
    struct CVec<InstanceRecord@ShaderRainDrops> instanceData; /* 24-byte CVec<InstanceRecord@ShaderRainDrops> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderRainDrops_EmitVerticesA 0x1400937b0 and ShaderRainDrops_EmitVerticesB 0x1400939e0 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "ps_main" of Shaders/RainDrops.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14009a3a0. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x14009a3a0). */
    void *cbParam0; /* Scalar parameter bound to ConstantBuffer<UCBConstants@ShaderRainDrops> (vtable 0x140358a10, New(0x38)) at +0x20 by Effect_AddFloatParamBound. */
    void *cbParam1; /* Scalar parameter bound to the same buffer at +0x24. */
    void *cbParam2; /* Scalar parameter bound to the same buffer at +0x28. */
    void *cbParam3; /* Scalar parameter bound to ConstantBuffer<UCBConstants2@ShaderRainDrops> (vtable 0x140358a28, New(0x30)) at +0x20 - the class uses a second small buffer for one float. */
    undefined field_0x148[8]; /* Never touched by the constructor, 0x14009a3a0 or the (shared) emitters 0x1400937b0/0x1400939e0; New(0x150) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderShadowMapping ShaderShadowMapping, *PShaderShadowMapping;

struct ShaderShadowMapping {
    struct Effect base; /* Parent proven by ShaderShadowMapping_Constructor 0x14009a610, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358a40 (RTTI .?AVShaderShadowMapping@@, type descriptor 0x1403c4b48). */
    struct CVec<InstanceRecord@ShaderShadowMapping> instanceData; /* 24-byte CVec<InstanceRecord@ShaderShadowMapping> triple (begin/end/capacityEnd); element size 0x2c. Proven twice: ShaderShadowMapping_EmitVerticesA 0x14009a970 and ShaderShadowMapping_EmitVerticesB 0x14009ab10 index the begin pointer with `cursor * 0x2c`, and the constructor's vector resize instantiation allocates count * 0x2c. */
    struct Technique *techniquePsMainR; /* Technique for pixel entry "ps_main_r" of Shaders/ShadowMapping.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14009a790. */
    struct Technique *techniquePsMainG; /* Technique for pixel entry "ps_main_g" of Shaders/ShadowMapping.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14009a790. */
    struct Technique *techniquePsMainB; /* Technique for pixel entry "ps_main_b" of Shaders/ShadowMapping.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14009a790. */
    void *textureArray0; /* Texture-array parameter from Effect_AddTextureArrayParam(effect,0,2) in 0x14009a790; 0x14009a970 re-points it. */
    void *cbParam0; /* Scalar parameter bound to ConstantBuffer<UCBConstants@ShaderShadowMapping> (vtable 0x140358b38, New(0x30)) at +0x20 by Effect_AddFloatParamBound - the only parameter. */
};

typedef struct ShaderShockwave ShaderShockwave, *PShaderShockwave;

struct ShaderShockwave {
    struct Effect base; /* Parent proven by ShaderShockwave_Constructor 0x14009acc0, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358b50 (RTTI .?AVShaderShockwave@@, type descriptor 0x1403c4bd0). */
    struct CVec<InstanceRecord@ShaderShockwave> instanceData; /* 24-byte CVec<InstanceRecord@ShaderShockwave> triple (begin/end/capacityEnd); element size 0x14. Proven twice: ShaderShockwave_EmitVerticesA 0x1400937b0 and ShaderShockwave_EmitVerticesB 0x1400939e0 index the begin pointer with `cursor * 0x14`, and the constructor's vector resize instantiation allocates count * 0x14. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "ps_main" of Shaders/Shockwave.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14009ae40. */
    void *texture0; /* Texture parameter, bind slot 0 (Effect_AddTextureParam(effect,0,2) in 0x14009ae40). */
    void *texture1; /* Texture parameter, bind slot 1. */
    void *texture2; /* Texture parameter, bind slot 2. */
    void *texture3; /* Texture parameter, bind slot 3. */
    void *cbParam1; /* Scalar parameter bound to ConstantBuffer<UCBConstants@ShaderShockwave> (vtable 0x140358c18, New(0x38)) at +0x24 by Effect_AddFloatParamBound. */
    void *cbParam2; /* Scalar parameter bound to the same buffer at +0x28. */
    void *cbParam0; /* Scalar parameter bound to the same buffer at +0x20. It sits after cbParam1/cbParam2 because 0x14009ae40 creates it last, not because the constant buffer orders it that way. */
    undefined field_0x158[8]; /* Never touched by the constructor, 0x14009ae40 or the (shared) emitters 0x1400937b0/0x1400939e0; New(0x160) proves it is a member. Trailing slot of this family. */
};

typedef struct ShaderShockwaveTemplate ShaderShockwaveTemplate, *PShaderShockwaveTemplate;

struct ShaderShockwaveTemplate {
    struct Effect base; /* Parent proven by ShaderShockwaveTemplate_Constructor 0x14009b260, which runs Effect::Effect (0x1400870a0) and then installs vtable 0x140358c30 (RTTI .?AVShaderShockwaveTemplate@@, type descriptor 0x1403c4c48). */
    struct CVec<InstanceRecord@ShaderShockwaveTemplate> instanceData; /* 24-byte CVec<InstanceRecord@ShaderShockwaveTemplate> triple (begin/end/capacityEnd); element size 0xc. Proven twice: ShaderShockwaveTemplate_EmitVerticesA 0x14009b630 and ShaderShockwaveTemplate_EmitVerticesB 0x14009b790 index the begin pointer with `cursor * 0xc`, and the constructor's vector resize instantiation allocates count * 0xc. */
    struct Technique *techniquePsMain; /* Technique for pixel entry "ps_main" of Shaders/ShockwaveTemplate.hlsl, built by Effect_BuildTechniqueFromBaseName in 0x14009b4b0. */
    void *cbParam0; /* Vector parameter bound to ConstantBuffer<UCBConstants@ShaderShockwaveTemplate> (vtable 0x140358d00, New(0x50), upload size 0x28) at +0x20 by Effect_AddVectorParamBound. */
    void *cbParam1; /* Scalar parameter bound to the same buffer at +0x40 by Effect_AddFloatParamBound. */
    void *cbParam2; /* Vector parameter bound to the same buffer at +0x30 by Effect_AddVectorParamBound. */
    undefined field_0x138[8]; /* Never touched by the constructor, 0x14009b4b0 or 0x14009b630/0x14009b790; New(0x140) proves it is a member. Trailing slot of this family. */
};

typedef struct Escadra Escadra, *PEscadra;

typedef struct SentinelList<Vec2> SentinelList<Vec2>, *PSentinelList<Vec2>;

struct SentinelList<Vec2> {
    struct DLL<Vec2> *head;
    longlong count;
};

struct Escadra { /* Highfleet 1.163 fleet (escadra) record: ISerializable -> Node -> Mark -> Escadra. 1560 bytes (0x618), proven by DynNewSerializable 0x1402024e0 case 0x147 (New(0x618) then Escadra::Escadra_Constructor 0x1400e36a0); Escadra_InitBaseFields 0x1400f7ab0 stores class code 0x147 and the classname "Escadra", and its highest write is the qword at 0x610. Own members run from Mark's end (0x248) to 0x618. 87 properties are registered by the Escadra override 0x1400feb90 (EscadraVFTABLE 0x14035e4e0 slot 7), which is the per-field evidence for most members; the constructor, base-field initialiser, copy path 0x1400e5530 and destructor 0x1400e4cd0 supply the rest. */
    struct Mark base; /* Inherited prefix, 584 = 0x248. Escadra_Constructor 0x1400e36a0 calls Mark::Mark 0x1400e46f0 and only then installs EscadraVFTABLE 0x14035e4e0; Escadra_Destructor 0x1400e4cd0 tail-jumps to Mark_Destructor 0x1400e5340. First own member at 0x248, which is both the size DynNewSerializable 0x1402024e0 allocates for Mark (code 0x47) and the lowest offset Escadra's own init/registration touch. Escadra is NOT a Location child: Location's vtable 0x14035e670 is a sibling, and Location_Constructor also starts from Mark::Mark. */
    undefined field1_0x248[8]; /* Highfleet visual for fleet texture slot 0: New(0x1a8) in Escadra_CreateTexture248 0x1400f48c0, initialised by the hgeSprite constructor and freed by operator delete(size 0x1a8) in Escadra_Destructor 0x1400e4cd0. Deliberately NOT typed Sprite *: that datatype is Highfleet's ISerializable Sprite class, which happens to share the 0x1a8 size, while this object is an HGE sprite created through HGE's own constructor. */
    undefined field2_0x250[8]; /* Visual for fleet texture slot 1 (index 1 of the same 0x1a8 sprite array; Escadra_CreateTexture248 indexes it as this+0x248+i*8). */
    undefined field3_0x258[8]; /* HGE texture object for slot 0, created through the HGE vtable call [*HGE+0x300] with size 0x100x0x100 in Escadra_CreateTexture248 0x1400f48c0 and destroyed through its own vtable slot 0 in Escadra_Destructor 0x1400e4cd0. */
    undefined field4_0x260[8]; /* HGE texture object for slot 1 (this+0x258+i*8). */
    undefined field5_0x268[8]; /* Visual for the second fleet picture pair, slot 0: New(0x1a8) hgeSprite built over the 0x100x0x80 texture in Escadra_CreateTexture268 0x1400f3860. */
    undefined field6_0x270[8]; /* Visual for the second picture pair, slot 1. */
    undefined field7_0x278[8]; /* HGE texture object (0x100x0x80) for slot 0 of the second picture pair. */
    undefined field8_0x280[8]; /* HGE texture object for slot 1 of the second picture pair. */
    struct SentinelList<ISerializable> mapShips; /* serialized as m_listMapShips through the 0x38-byte list property class (PTR_LAB_140354b38) with kind code 4. Head at 0x288, count at 0x290: Escadra_Constructor 0x1400e36a0 self-links a New(0x18) sentinel into 0x288 and Escadra_Destructor 0x1400e4cd0 walks the list destroying every cell's data object through its deleting destructor. */
    undefined field10_0x298[8]; /* Unidentified 8 bytes zeroed by Escadra_InitBaseFields 0x1400f7ab0 (param_1[0x53]); not registered, no reader found. */
    struct SentinelList<Link> field11_0x2a0; /* Intrusive list header, head at 0x2a0 and count at 0x2a8, serialized as m_listLastLocations through the ListLinksProperty class (PTR_ListLinksProperty_ScalarDeletingDestructor_140354b60). Escadra_Constructor 0x1400e36a0 self-links a New(0x28) sentinel here, so the sentinel/cell shape is larger than SentinelList<ISerializable> and the element type is a Link; left untyped on purpose. Escadra_CopyFrom 0x1400e5530 frees the old header with the vector-style helper. */
    double lastRepairTime; /* serialized as lastRepairTime (DProperty at this+0x2b0). Zeroed by Escadra_InitBaseFields 0x1400f7ab0 as one qword. */
    struct Link body; /* Embedded Link whose node field (this+0x2c0) holds the escadra's Body: Escadra_ClearMapModeFields 0x1400f9170 and Escadra_ApplyMapModeFields 0x1400f92b0 load [this+0x2c0] and write Body scale fields at +0x564..+0x580, and Escadra_Destructor 0x1400e4cd0 destroys that object through its vtable +0x48. Not serialized (no .id registration), not re-linked by CopyFrom. */
    struct Vec2 targetPos; /* serialized as m_target_pos.x / m_target_pos.y (FProperties at this+0x2d0 and this+0x2d4). Escadra_ClearMapModeFields 0x1400f9170 copies Mark's position here with one 8-byte move. */
    struct Link target; /* serialized as m_target.id (I64Property at this+0x2e8). LinkVFTABLE installed by Escadra_Constructor 0x1400e36a0, re-linked by Escadra_CopyFrom 0x1400e5530 through ReassignLinkNode, freed by Escadra_Destructor 0x1400e4cd0; the node pointer is read as a sound source in Mark::Mark_UpdateIntel 0x140119140. */
    struct Vec2 targetBoomer; /* serialized as m_target_boomer.x / m_target_boomer.y (FProperties at this+0x2f0 and this+0x2f4). */
    int boomerAmount; /* serialized as m_boomer_amount (IProperty at this+0x2f8). */
    undefined field18_0x2fc[4]; /* Unidentified 4 bytes between m_boomer_amount and the m_last_city Link. */
    struct Link lastCity; /* serialized as m_last_city.id (I64Property at this+0x310). Third embedded Link, initialised/re-linked/freed like the others. */
    struct SentinelList<Vec2> waypoints;
    undefined field21_0x328[16]; /* Intrusive list header, head at 0x328 and count at 0x330, serialized as m_listTargets through the ListLinksProperty class. Escadra_Constructor 0x1400e36a0 self-links a New(0x28) sentinel here, so like m_listLastLocations it is a Link-element list and is left untyped. */
    struct Link inCity; /* serialized as m_incity.id (I64Property at this+0x348). Fourth embedded Link. */
    struct Link garrisonLocation; /* Fifth embedded Link: Escadra_Constructor 0x1400e36a0 installs LinkVFTABLE at 0x350 and Escadra_Destructor 0x1400e4cd0 releases it, but nothing registers a serializer key for it and Escadra_CopyFrom 0x1400e5530 never re-links it, so its role is unknown. */
    float altitudeNeed; /* serialized as m_altitude_need (FProperty at this+0x368). Zeroed by Escadra_ClearMapModeFields 0x1400f9170 and set to 9000.0 by Escadra_ApplyMapModeFields 0x1400f92b0. */
    float climbRate?; /* Unidentified 4 bytes: Escadra_InitBaseFields 0x1400f7ab0 zeroes the qword at 0x368, which covers this slot, but nothing else references it. */
    float altitudeAi; /* serialized as m_altitude_ai (FProperty at this+0x370). Default 0x460ca000 = 9000.0 from Escadra_InitBaseFields 0x1400f7ab0. */
    int elintGradeMax?; /* Unidentified 4 bytes zeroed by Escadra_InitBaseFields 0x1400f7ab0 (`MOV dword [param_1+0x374],0`). */
    struct Link field28_0x378; /* Sixth embedded Link: LinkVFTABLE at 0x378, SetLink()-cleared by Escadra_InitBaseFields 0x1400f7ab0 and released by the destructor. No serializer key. */
    struct Link field29_0x390; /* Seventh embedded Link at 0x390, same evidence as 0x378. */
    int role; /* serialized as m_role (IProperty at this+0x3a8). Escadra_BuildRoutePath 0x1400f1940 compares it with 6 to apply the closer approach penalty; Escadra_CopyFrom 0x1400e5530 copies it 4 bytes wide. */
    int aiState; /* serialized as m_ai_state (IProperty at this+0x3ac). Default 1: Escadra_InitBaseFields 0x1400f7ab0 stores a qword 1 at 0x3ac, covering this and aiSubstate. */
    int aiSubstate; /* serialized as m_ai_substate (IProperty at this+0x3b0). */
    float aiF1; /* serialized as m_ai_f1 (FProperty at this+0x3b4): first scratch float of the AI state block. */
    float aiF2; /* serialized as m_ai_f2 (FProperty at this+0x3b8). */
    float aiF3; /* serialized as m_ai_f3 (FProperty at this+0x3bc). */
    struct EscadraName field36_0x3c0; /* EscadraName: Escadra_InitBaseFields 0x1400f7ab0 assigns the empty string to this+0x3c0 (length 0x3d0, capacity 0x3d8) and Escadra_Destructor 0x1400e4cd0 releases it. No serializer key, so the name is left empty. */
    int aiStateLast; /* serialized as m_ai_state_last (IProperty at this+0x3e0). Default 1 from Escadra_InitBaseFields 0x1400f7ab0. */
    int aiSubstateLast; /* serialized as m_ai_substate_last (IProperty at this+0x3e4). */
    float aiF1Last; /* serialized as m_ai_f1_last (FProperty at this+0x3e8). */
    float aiF2Last; /* serialized as m_ai_f2_last (FProperty at this+0x3ec). */
    float aiF3Last; /* serialized as m_ai_f3_last (FProperty at this+0x3f0). */
    undefined field42_0x3f4[4]; /* Unidentified 4 bytes between the AI block and the m_target_last Link. */
    struct Link targetLast; /* serialized as m_target_last.id (I64Property at this+0x408). Eighth embedded Link. */
    int goodsCapacity; /* serialized as m_goods_capacity (IProperty at this+0x410). */
    int goods; /* serialized as m_goods (IProperty at this+0x414). */
    int goodsAmount; /* serialized as m_goods_amount (IProperty at this+0x418). */
    float goodsPrice; /* serialized as m_goods_price (FProperty at this+0x41c). */
    float refuelTimer; /* serialized as m_refuel_timer (FProperty at this+0x420). */
    float refuelAmount; /* serialized as m_refuel_amount (FProperty at this+0x424). */
    float loadingTime; /* serialized as m_loading_time (FProperty at this+0x428). */
    float radarOn; /* serialized as m_radar_on (FProperty at this+0x42c). Default 1.0f (0x3f800000) from Escadra_InitBaseFields 0x1400f7ab0. */
    float radarAi; /* serialized as m_radar_ai (FProperty at this+0x430). Default 1.0f. */
    float radarTimer; /* serialized as m_radar_timer (FProperty at this+0x434). */
    byte radarPing; /* serialized as m_radar_ping (BProperty at this+0x438). Raw flag byte. */
    undefined field55_0x439[3]; /* Unidentified 3 bytes between m_radar_ping and m_radar_angle. */
    float radarAngle; /* serialized as m_radar_angle (FProperty at this+0x43c). */
    float radarAnglePre; /* serialized as m_radar_angle_pre (FProperty at this+0x440). */
    int radarMode; /* serialized as m_radar_mode (IProperty at this+0x444). Default 3 from Escadra_InitBaseFields 0x1400f7ab0 (which stores the qword 3 at 0x444, covering this and the next dword). */
    float radarCircle; /* serialized as m_radar_circle (FProperty at this+0x448). */
    float radarSector; /* serialized as m_radar_sector (FProperty at this+0x44c). */
    byte radarSectorOn; /* serialized as m_radar_sector_on (BProperty at this+0x450). Raw flag byte; cleared with m_radar_ground_on by the word store at 0x450 in Escadra_InitBaseFields 0x1400f7ab0. */
    byte radarGroundOn; /* serialized as m_radar_ground_on (BProperty at this+0x451). Raw flag byte. */
    undefined field63_0x452[2]; /* Unidentified 2 bytes between the radar flag pair and m_irst_sector. */
    float irstSector; /* serialized as m_irst_sector (FProperty at this+0x454). */
    int freeBeacons; /* serialized as m_freeBeacons (IProperty at this+0x458). Default 10 from Escadra_InitBaseFields 0x1400f7ab0. */
    float rpm; /* serialized as m_rpm (FProperty at this+0x45c): engine rpm shown in the fleet panel. */
    byte thrustActive?; /* Single unidentified byte at 0x460: Escadra_InitBaseFields 0x1400f7ab0 clears it with the word store at 0x460, which also clears enginesOn at 0x461, but no serializer key is bound here. */
    byte enginesOn; /* serialized as m_engines_on (BProperty at this+0x461). Raw flag byte; set to 0 by Escadra_ClearMapModeFields 0x1400f9170 and to 1 by Escadra_ApplyMapModeFields 0x1400f92b0. */
    undefined field69_0x462[2]; /* Unidentified 2 bytes between m_engines_on and m_velocity_coef. */
    float velocityCoef; /* serialized as m_velocity_coef (FProperty at this+0x464). Set to 0 by ClearMapModeFields and to 1.0f by ApplyMapModeFields. */
    undefined field71_0x468[1]; /* Single unidentified byte zeroed by Escadra_InitBaseFields 0x1400f7ab0 (`MOV byte [param_1+0x468],0`); not registered. */
    undefined field72_0x469[3]; /* Unidentified 3 bytes up to the 8-byte slot at 0x46c. */
    float field73_0x46c; /* 4-byte floating-point value, meaning unproved. MapUi_SelectFleet 0x140251fd0 reads this region with MOVSS XMM0,[RCX+0x46c] at 0x140251ff3 and compares it against zero with UCOMISS/JP/JNZ. Escadra_InitBaseFields 0x1400f7ab0 clears the enclosing region with an 8-byte zero; that store does not prove an 8-byte semantic member. Carved from the existing undefined[8] at 0x46c; 0x470..0x473 remain undefined. No semantic name inferred. */
    undefined4 field74_0x470;
    undefined field75_0x474[4]; /* Unidentified 4 bytes zeroed by Escadra_InitBaseFields 0x1400f7ab0 (`MOV dword [param_1+0x474],0`). */
    float spareParts; /* serialized as m_spare_parts (FProperty at this+0x478). */
    float teleHp; /* serialized as m_tele_hp (FProperty at this+0x47c): current hull of the fleet telemetry block shown on the strategic map. */
    float teleHpMax; /* serialized as m_tele_hp_max (FProperty at this+0x480). */
    float teleRepairScores; /* serialized as m_tele_repair_scores (FProperty at this+0x484). */
    float initHp; /* serialized as m_init_hp (FProperty at this+0x488). */
    int initNukes; /* serialized as m_init_nukes (IProperty at this+0x48c). */
    int initCrafts; /* serialized as m_init_crafts (IProperty at this+0x490). */
    float teleAirspeed; /* serialized as m_tele_airspeed (FProperty at this+0x494). */
    double teleFuelTotal; /* serialized as m_tele_fuel_total (DProperty at this+0x498: 8-byte element, confirmed by Escadra_CopyFrom 0x1400e5530 moving a full qword). */
    double teleFuelCapacity; /* serialized as m_tele_fuel_capacity (DProperty at this+0x4a0). */
    double teleFuelNeedCruise; /* serialized as m_tele_fuel_need_cr (DProperty at this+0x4a8). */
    double teleFuelNeedReal; /* serialized as m_tele_fuel_need_real (DProperty at this+0x4b0). */
    float teleRange; /* serialized as m_tele_range (FProperty at this+0x4b8; the registration order differs from the address order, which is why this one sits after the doubles). */
    int teleCrewTotal; /* serialized as m_tele_crew_total (IProperty at this+0x4bc). */
    int teleCrewCapacity; /* serialized as m_tele_crew_capacity (IProperty at this+0x4c0). */
    float teleFirepower; /* serialized as m_tele_firepower (FProperty at this+0x4c4). */
    float teleCombatValue; /* serialized as m_tele_combatvalue (FProperty at this+0x4c8). */
    float teleAaValue; /* serialized as m_tele_aavalue (FProperty at this+0x4cc). */
    float teleRadar; /* serialized as m_tele_radar (FProperty at this+0x4d0). */
    float teleTracking; /* serialized as m_tele_tracking (FProperty at this+0x4d4). */
    float teleElint; /* serialized as m_tele_elint (FProperty at this+0x4d8). */
    float teleIrst; /* serialized as m_tele_irst (FProperty at this+0x4dc). */
    float teleJammer; /* serialized as m_tele_jammer (FProperty at this+0x4e0). */
    int teleNukes; /* serialized as m_tele_nukes (IProperty at this+0x4e4). */
    int teleNukesArm; /* serialized as m_tele_nukes_arm (IProperty at this+0x4e8). */
    undefined field101_0x4ec[4]; /* Unidentified 4 bytes inside the telemetry block, zeroed by Escadra_InitBaseFields 0x1400f7ab0 but with no serializer key. */
    float teleNukesRange; /* serialized as m_tele_nukes_range (FProperty at this+0x4f0). */
    float teleCraftRange; /* serialized as m_tele_craft_range (FProperty at this+0x4f4). */
    float teleCraftMinRange; /* serialized as m_tele_craft_min_range (FProperty at this+0x4f8). Default FLT_MAX (0x7f7fffff) from Escadra_InitBaseFields 0x1400f7ab0. */
    float teleCraftMinSpeed; /* serialized as m_tele_craft_min_speed (FProperty at this+0x4fc). Default FLT_MAX written as the low dword of a qword store, which also clears 0x500. */
    float field106_0x500; /* Unidentified 4 bytes cleared by the qword store at 0x4fc in Escadra_InitBaseFields 0x1400f7ab0; no serializer key. */
    undefined field107_0x504[4]; /* Unidentified 4 bytes cleared immediately after by Escadra_InitBaseFields 0x1400f7ab0 (`MOV dword [param_1+0x504],0`). */
    float field108_0x508; /* Default FLT_MAX (0x7f7fffff) written by Escadra_InitBaseFields 0x1400f7ab0 at 0x508. No serializer key: hypothesis, an unused range ceiling (same FLT_MAX idiom as teleCraftMinRange). */
    float launchCooldown[2]; /* Unidentified 8 bytes zeroed as a qword by Escadra_InitBaseFields 0x1400f7ab0 at 0x50c. */
    float field110_0x514[2]; /* Unidentified 8 bytes; Escadra_Constructor 0x1400e36a0 clears the qword at 0x514. */
    undefined field111_0x51c[4]; /* Unidentified 4 bytes between 0x51c and the m_inventory pointer. */
    struct Node *inventory; /* serialized as m_inventory through an OProperty (kind code 3) bound to this+0x520. Escadra_InitBaseFields 0x1400f7ab0 allocates New(0x128) and runs Node::Node on it (0x128 = Node's size), and Escadra_CopyFrom 0x1400e5530 replaces it with CopyObject(source+0x520) followed by AssignRandomId. Typed Node * because 0x128 bytes plus a Node::Node call is exactly Node. */
    float resetUnloadTime; /* serialized as resetUnloadTime (FProperty at this+0x528). This key is already camelCase in the game's table, so the member keeps it verbatim. */
    byte canBeUnloaded; /* serialized as canBeUnloaded (BProperty at this+0x52c). Raw flag byte; default 1 from Escadra_InitBaseFields 0x1400f7ab0. */
    undefined field115_0x52d[3]; /* Unidentified 3 bytes between canBeUnloaded and attackDeviationAngle. */
    float attackDeviationAngle; /* serialized as attackDeviationAngle (FProperty at this+0x530). */
    undefined field117_0x534[4]; /* Unidentified 4 bytes between attackDeviationAngle and the 0x538 vector header. */
    undefined field118_0x538[24]; /* 24-byte vector header (begin 0x538, end 0x540, capacity 0x548): Escadra_Constructor 0x1400e36a0 zeroes the triple and Escadra_Destructor 0x1400e4cd0 releases it through 0x1400e4c00. That destructor advances by 0x38 bytes per element and calls freeLinkMemory_ on two embedded Links at +0 and +0x18 of each element, so the element type is a 0x38-byte record with two Links; left untyped until that record is identified. */
    struct CVec<ISerializable> lastPlayerPositions; /* serialized as vecLastPlayerPositions through the 56-byte vector-property class (VPropertyVFTABLE, kind code 5). std::vector<LastPlayerPosData*>: Escadra_CopyFrom 0x1400e5530 reallocs with vec_realloc_insert(this+0x550, end, capacity) and deep-copies each element, allocating New(0x70) LastPlayerPosData objects (code CODE_LASTPLAYERPOSDATA) for every source element; Escadra_Destructor 0x1400e4cd0 deletes each element and frees [begin, capacity). */
    byte needCheckAutostrike; /* serialized as needCheckAutostrike (BProperty at this+0x568). Raw flag byte, zeroed by Escadra_InitBaseFields 0x1400f7ab0. */
    undefined field121_0x569[3]; /* Unidentified 3 bytes between needCheckAutostrike and skirmishAADs. */
    int skirmishAADs; /* serialized as skirmishAADs (IProperty at this+0x56c). Last registered field of Escadra's own register-properties override 0x1400feb90. */
    float pumpAudioRamp; /* Unidentified 4 bytes zeroed by the qword store at 0x56c in Escadra_InitBaseFields 0x1400f7ab0; no serializer key. */
    float nearCacheTimer; /* Default -FLT_MAX (0xff7fffff) from Escadra_InitBaseFields 0x1400f7ab0 at 0x574. No serializer key; hypothesis, the negative counterpart of the 0x508 FLT_MAX default. */
    float midCacheTimer; /* Default -FLT_MAX at 0x578, same evidence as 0x574. */
    float farCacheTimer; /* Default -FLT_MAX at 0x57c, same evidence as 0x574. */
    struct CVec<Link> nearEscadras; /* First of six std::vector<Link> members: Escadra_Constructor 0x1400e36a0 clears the triple and Escadra_Destructor 0x1400e4cd0 releases 0x580, 0x598, 0x5b0, 0x5c8, 0x5e0 and 0x5f8 each through 0x1400052b0, a vector destructor that calls freeLinkMemory_ on every 0x18-byte element. No serializer key and no named consumer found yet, so the six slots stay unnamed. */
    struct CVec<Link> midEscadras; /* Second std::vector<Link> (0x598..0x5b0); identical constructor/destructor evidence. */
    struct CVec<Link> farEscadras; /* Third std::vector<Link> (0x5b0..0x5c8). */
    struct CVec<Link> nearLocations; /* Fourth std::vector<Link> (0x5c8..0x5e0). */
    struct CVec<Link> midLocations; /* Fifth std::vector<Link> (0x5e0..0x5f8). */
    struct CVec<Link> farLocations; /* Sixth std::vector<Link> (0x5f8..0x610). */
    undefined field133_0x610[8]; /* Trailing 8 bytes of the 1560-byte allocation: Escadra_InitBaseFields 0x1400f7ab0 zeroes the qword at 0x610 and nothing else references it. */
};

typedef struct EscadraVFTABLE EscadraVFTABLE, *PEscadraVFTABLE;

typedef struct MarkVFTABLE MarkVFTABLE, *PMarkVFTABLE;

struct MarkVFTABLE { /* 140331e90 */
    struct NodeVFTABLE nodeVftable;
    pointer field1_0x160;
    pointer khivaLaunchMarkers;
    pointer field3_0x170;
    pointer getAlignment;
    pointer field5_0x180;
};

struct EscadraVFTABLE { /* 140332328 */
    struct MarkVFTABLE markVfTable;
};

typedef struct Explosion Explosion, *PExplosion;

struct Explosion { /* Highfleet 1.163 explosion record: ISerializable -> Node -> Mark -> Explosion, 616 bytes (0x268). Size from DynNewSerializable 0x1402024e0 (New(0x268) immediately before the constructor 0x1400e3c70); class code 8263 = CODE_EXPLOSION = 0x2047, i.e. Mark's 0x47 plus one inheritance bit. Own region 0x248..0x268: five floats and two flag bytes registered by 0x140100c30, plus an unidentified dword at 0x25c and six trailing pad bytes. The class owns no resources - its scalar-deleting destructor 0x1400e7d40 only chains Mark_Destructor. */
    struct Mark base; /* Inherited prefix, 584 = 0x248. The constructor 0x1400e3c70 calls Mark::Mark 0x1400e46f0 and then installs vtable 0x14035ecb8; the scalar-deleting destructor 0x1400e7d40 calls Mark_Destructor 0x1400e5340. Class code is 8263 = 0x2047 = Mark's 0x47 plus the 0x2000 inheritance bit, and DynNewSerializable 0x1402024e0 allocates New(0x268) right before calling this constructor. The vtable is MarkVFTABLE-shaped: its slots 8+ continue with Node's shared implementations (0x14035ecf8 = 0x1402805e0 = Mark slot 8), and slot 7 is the Explosion property registration 0x140100c30. */
    float life; /* serialized as m_life (FProperty bound to this+0x248 by Explosion_AddProperty 0x140100c30 = vtable 0x14035ecb8 slot 7). The constructor zeroes the qword at 0x248 and Explosion_CopyConstructor 0x1400e3b80 copies it. */
    float power; /* serialized as m_power (FProperty at this+0x24c). */
    float emission; /* serialized as m_emmision (FProperty at this+0x250) - the game's own misspelling; the member keeps camelCase. Zeroed as the low half of the qword store at 0x250 in 0x1400e3c70. */
    float radius; /* serialized as m_radius (FProperty at this+0x254); high half of the same qword store. */
    float explosive; /* serialized as m_explosive (FProperty at this+0x258; the decompiler prints the offset as decimal 600). Zeroed by the dword store at 0x258 in 0x1400e3c70. */
    undefined field6_0x25c[4]; /* Unidentified 4 bytes between m_explosive and the two flag bytes. No registration binds it, the constructor does not zero it (its stores skip from 0x258 to 0x260) and the copy constructor skips it too. */
    byte isNuclear; /* serialized as isNuclear (BProperty at this+0x260); raw flag byte, cleared with the word store at 0x260 in 0x1400e3c70. */
    byte isShipDamaged; /* serialized as isShipDamaged (BProperty at this+0x261); same word store. */
    undefined field9_0x262[6]; /* Trailing 6 bytes of the New(0x268) allocation (the last member ends at 0x262); no constructor, registration, copy or reader references 0x262..0x268. */
};

typedef struct FX FX, *PFX;

typedef struct HgeParticleSystemInfo HgeParticleSystemInfo, *PHgeParticleSystemInfo;

struct HgeParticleSystemInfo {
    void *sprite;
    int emission;
    float lifetime;
    float particleLifeMin;
    float particleLifeMax;
    float direction;
    float spread;
    bool relative;
    undefined field8_0x21;
    undefined field9_0x22;
    undefined field10_0x23;
    float speedMin;
    float speedMax;
    float gravityMin;
    float gravityMax;
    float radialAccelMin;
    float radialAccelMax;
    float tangentialAccelMin;
    float tangentialAccelMax;
    float sizeStart;
    float sizeEnd;
    float sizeVar;
    float spinStart;
    float spinEnd;
    float spinVar;
    float colorR;
    float colorG;
    float colorB;
    float colorA;
    float dColorR;
    float dColorG;
    float dColorB;
    float dColorA;
    float age;
    float terminalAge;
};

struct FX {
    struct ISerializable base; /* Inherited ISerializable prefix. FXPS_Constructor 0x140123c00 installs FXVFTABLE and writes the class name literal "FXPS" through the inherited classname field. */
    undefined field1_0x48[8]; /* Round-1 leftover: 8 unnamed single-byte fields merged into one hole (0x48..0x50). FXPS_Constructor 0x140123c00 stores inside at 0x48. Split this hole from that constructor evidence (evidence/fx-round2.md), not from guesswork. */
    struct DLL<Link> *linkList;
    undefined8 linkCount;
    undefined field4_0x60[8]; /* Round-1 leftover: 8 unnamed single-byte fields merged into one hole (0x60..0x68). Split this hole from that constructor evidence (evidence/fx-round2.md), not from guesswork. */
    struct EscadraName field5_0x68;
    undefined field6_0x88[48]; /* Round-1 leftover: 48 unnamed single-byte fields merged into one hole (0x88..0xb8). FXPS_Constructor 0x140123c00 stores inside at 0x88, 0x8c, 0x94, 0x9c, 0xa4, 0xac, 0xb0. Split this hole from that constructor evidence (evidence/fx-round2.md), not from guesswork. */
    bool isGui; /* Created by retype action */
    undefined field8_0xb9[3]; /* Round-1 leftover: 3 unnamed single-byte fields merged into one hole (0xb9..0xbc). Split this hole from that constructor evidence (evidence/fx-round2.md), not from guesswork. */
    int field9_0xbc;
    undefined field10_0xc0[4]; /* Round-1 leftover: 4 unnamed single-byte fields merged into one hole (0xc0..0xc4). FXPS_Constructor 0x140123c00 stores inside at 0xc0. Split this hole from that constructor evidence (evidence/fx-round2.md), not from guesswork. */
    float field11_0xc4;
    float field12_0xc8;
    undefined field13_0xcc[48]; /* Round-1 leftover: 48 unnamed single-byte fields merged into one hole (0xcc..0xfc). FXPS_Constructor 0x140123c00 stores inside at 0xd0, 0xd8, 0xe0, 0xe8, 0xf0, 0xf8. Split this hole from that constructor evidence (evidence/fx-round2.md), not from guesswork. */
    float dissipationRate; /* Fraction of emission scale lost over effect lifetime: Trail_UpdateAll 0x140124280 computes scale at +0xac as 1 - this*(age/lifetime). Particle creation at 0x140122e10 applies that scale to initial size and life. FireShell writes 0.5/0.7; burning particles write 1.0. Descriptive name; no serialized property name found. */
    undefined field15_0x100[12]; /* Unresolved remainder 0x100..0x10c of the former 0x100..0x110 hole. FXPS_Constructor 0x140123c00 stores at 0x104; see evidence/fx-round2.md. motionTrail at 0x10c and randomStartFrame at 0x10e were split out using verified consumers. */
    bool motionTrail; /* Motion-driven particle mode. Update logic at 0x140120470 suppresses spawning for movement <=0.1 units and orients new particles along motionAngle-pi/2. FireShell writes byte 1 at 0x14003158a; FX constructor clears the byte. Descriptive name. */
    undefined1 field17_0x10d; /* Unresolved byte at 0x10d. Stored by FXPS_Constructor 0x140123c00 and dust_JET2 setup; no reader was established in the reviewed FX update, draw, particle-creation or list-update paths. */
    bool randomStartFrame; /* Particle creation at 0x140122e10 selects a random animation start frame when this flag is nonzero, otherwise frame zero. Set by FireShell smoke_08 and burning smoke_05; cleared by FX constructor. */
    undefined1 field19_0x10f; /* Unresolved byte at 0x10f. FXPS_Constructor 0x140123c00 stores 1 here; purpose unproven. Retained from the former 0x100..0x110 hole. */
    float sizePulseRate; /* Controls phase rate of the size-delta modulation in update logic at 0x140120470. The resulting 0.5+0.25*(sin(1.35*phase)+sin(phase)) factor scales particle size delta in creation at 0x140122e10; zero disables modulation. Descriptive mechanism-based name; designer intent unknown. */
    float fadeInTime; /* Particle drawing at 0x14011f690 multiplies alpha by clamp(particleAge/this,0,1); zero disables the ramp. Particle age is advanced by frame time in update logic at 0x140120470. FireShell uses 0.3 for smoke. Descriptive name. */
    undefined field22_0x118[4]; /* Round-1 leftover: 4 unnamed single-byte fields merged into one hole (0x118..0x11c). FXPS_Constructor 0x140123c00 stores inside at 0x118. Split this hole from that constructor evidence (evidence/fx-round2.md), not from guesswork. */
    float velocityDamping; /* Copied into particle +0x98 (scaled by the linked factor at FX+0xd8 when present) by creation at 0x140122e10; update logic at 0x140120470 applies v -= damping*v*dt. FireShell writes 0.1; Body_DieExplode 0x140023ac0 writes 0.7. */
    undefined4 field24_0x120; /* Unresolved 0x120..0x124 remainder of the former 0x120..0x178 hole. The separately recovered float at 0x124 is particlesPerDistance. */
    float particlesPerDistance; /* Update logic at 0x140120470 accumulates distance*(this/scale_at_0xac) at +0x220 and takes the larger of this distance-based count and time/emission count, capped at 50; zoom/flag can halve it. FireShell writes 0.02. Descriptive name. */
    undefined field26_0x128[80]; /* Unresolved remainder 0x128..0x178 of the former round-1 hole. Original FXPS_Constructor 0x140123c00 evidence records stores at 0x128, 0x12c, 0x134, 0x138, 0x148, 0x14a, 0x14c, 0x150, 0x154, 0x15c, 0x164 and additional offsets; see evidence/fx-round2.md. No names or layouts for these members were applied in this pass. */
    undefined8 *field27_0x178;
    struct HgeParticleSystemInfo particleSystemInfo;
    undefined field29_0x204[108]; /* Round-1 leftover: 108 unnamed single-byte fields merged into one hole (0x204..0x270). FXPS_Constructor 0x140123c00 stores inside at 0x208, 0x218, 0x21c, 0x224, 0x228, 0x230, 0x238, 0x240, 0x244, 0x258, 0x25c. Split this hole from that constructor evidence (evidence/fx-round2.md), not from guesswork. */
};

typedef struct FXVFTABLE FXVFTABLE, *PFXVFTABLE;

struct FXVFTABLE {
    struct ISerializableVFTABLE field0_0x0;
};

typedef struct GfxQuad GfxQuad, *PGfxQuad;

typedef struct GfxQuadCorner GfxQuadCorner, *PGfxQuadCorner;

struct GfxQuadCorner { /* One corner of the Highfleet 1.163 HGE quad record (/_Gfx/GfxQuad): position, per-corner rotation basis, ARGB colour and a run of 8-byte texture-coordinate slots. 0x58 bytes. Stride proven by IMUL R8,RAX,0x58 (Gfx_QuadSetCornerField8 0x140172ee9, setSpriteFields 0x140172ae9) and by the all-four stores at +8/+0x60/+0xb8/+0x110; field offsets from the constructor 0x140171d50, hgeSprite_SetFrame 0x14016cfa0, Gfx_QuadSetGeometry 0x1401720e0, Gfx_QuadPositionFromExtents 0x1401725c0 and Gfx_QuadSetFlip 0x140172b10. Not to be confused with /_Sprite/Sprite (a different class that is the same 0x1a8 size). */
    struct Vec2 position; /* Corner position, two float stores. x: MOVSS [RCX],XMM1 (Gfx_QuadSetCornerXY 0x140172564), MOVSS [RCX+0x188]-derived store in Gfx_QuadPositionFromExtents 0x1401726..; y: MOVSS [RCX+4],XMM2 (0x140172592). Gfx_QuadSetGeometry 0x1401720e0 writes all four corners' positions into float slots 0x0/0x1, 0x16/0x17, 0x2c/0x2d, 0x42/0x43. */
    float field8; /* 4-byte float at +8, written but never read in the analysed code: Gfx_QuadSetCornerField8 0x140172ee0 stores XMM1 here for one corner (0x140172f09 for corner 0) or all four (+0x60/+0xb8/+0x110), and the constructor zeroes it (MOV dword [RBX+8],EAX at 0x140172022). Slot name only, not a role name. */
    float angle; /* Per-corner rotation in radians. Gfx_QuadSetGeometry 0x1401720e0 stores its rotation argument into float slots 3/0x19/0x2f/0x45 and stores 0.0 for the axis-aligned branch; Gfx_QuadPositionFromExtents 0x1401725dd (MOV dword [RCX+0xc],EAX with EAX=0) clears it. */
    float cos; /* cos(-angle) of the same rotation: Gfx_QuadSetGeometry stores 1.0 in the unrotated branch and cosf(-rotation) in the rotated one (float slots 4/0x1a/0x30/0x46). Gfx_QuadPositionFromExtents writes the 8-byte pair 1.0f/0.0f over +0x10/+0x14 at 0x1401725e0. */
    float sin; /* sin(-angle), the partner of cos: Gfx_QuadSetGeometry float slots 5/0x1b/0x31/0x47 (0.0 when unrotated), zeroed with cos by Gfx_QuadPositionFromExtents 0x1401725e0. */
    uint colour; /* 32-bit ARGB. Constructor default 0xFFFFFFFF: MOV dword [RBX+0x18],0xffffffff at 0x1401720b0 (and +0x70/+0xc8/+0x120 for the other corners). setSpriteFields 0x140172ae0 writes its integer argument here: MOV [R8+RCX+0x18],EDX at 0x140172aed (single corner) or +0x18/+0x60/+0xb8/+0x110 (all four). */
    struct Vec2 uvRect0; /* Normalised uv of frame rect 0 (GfxQuad+0x170/+0x17c divided by the texture size). Constructor 0x140171f07 (u) and 0x140171ee4 (v), recomputed per frame by hgeSprite_SetFrame 0x14016cfa0, and mirrored by Gfx_QuadSetFlip 0x140172bbb.. (horizontal branch swaps the dword at +0x1c with +0x74 and +0x124 with +0xcc, vertical branch +0x1c with +0x124 and +0x74 with +0xcc). */
    struct Vec2 uvRect1; /* Normalised uv of alternative rect 1 (GfxQuad+0x174/+0x180). Constructor 0x140171f6b/0x140171f70, recomputed by hgeSprite_SetFrame, zeroed as a pair when both rect-1 coordinates are 0 (0x140171f35/0x140171f38), and mirrored by Gfx_QuadSetFlip with the same opposite-corner pairing as uvRect0 (+0x24/+0x28 <-> +0x12c/+0x130 or +0x7c/+0x80 <-> +0xcc/+0xd0). */
    undefined field8_0x2c[8]; /* Unused 8-byte slot in the run of texture-coordinate slots that starts at +0x1c (+0x1c, +0x24, +0x2c, +0x34, +0x3c, +0x44, +0x4c). Neither the constructor 0x140171d50, hgeSprite_SetFrame 0x14016cfa0, Gfx_QuadSetGeometry 0x1401720e0, Gfx_QuadPositionFromExtents 0x1401725c0 nor Gfx_QuadSetFlip 0x140172b10 reads or writes it. */
    struct Vec2 uvRect2; /* Normalised uv of alternative rect 2 (GfxQuad+0x178/+0x184). Constructor 0x140172052 (u) and 0x140172057 (v), recomputed by hgeSprite_SetFrame, and mirrored by Gfx_QuadSetFlip with the same opposite-corner pairing as uvRect0 (+0x34/+0x38 <-> +0x13c/+0x140 or +0x8c/+0x90 <-> +0xe4/+0xe8). */
    undefined field10_0x3c[8]; /* Second unused 8-byte slot of the +0x1c texture-coordinate run. No writer or reader among 0x140171d50, 0x14016cfa0, 0x1401720e0, 0x1401725c0, 0x140172b10. */
    struct Vec2 uvUnit; /* Texture-coordinate slot that always holds the unit square per corner - (0,0) at corner 0, (1,0) at corner 1, (1,1) at corner 2, (0,1) at corner 3 - written by the constructor 0x140172009 (qword 0 at +0x44), 0x14017206c (1.0f at +0x9c), 0x140172077 (+0xf4), 0x14017208b (+0x150); swapped by Gfx_QuadSetFlip like the rect slots. The 0/1 values are proven, the 'normalised full texture' reading is a hypothesis. */
    struct Vec2 extentPx; /* Not a normalised uv: Gfx_QuadSetGeometry 0x1401720e0 writes (GfxQuad.extentX, GfxQuad.extentY) - the quad size in texture pixels - into float slots 0x13/0x14, 0x29/0x2a, 0x3f/0x40, 0x55/0x56, and Gfx_QuadPositionFromExtents 0x14017262f.. does the same (MOVSS [RCX+0x4c],XMM6 etc.). Gfx_QuadSetFlip never swaps it, which is why it is not grouped with the four rect-coordinate slots. */
    float scaleSign; /* +1.0 or -1.0, replicated into all four corners: Gfx_QuadSetGeometry writes 1.0f (0x1403524d8) when its halfWidth argument is > 0 and -1.0f (0x1403524ec) otherwise (float slots 0x15/0x2b/0x41/0x57). The constructor's reset leaves 1.0 at 0x15 (Matrix3x3_Identity 0x14016d820, called from 0x140171d9a, stores 1.0 at float index 0x15 and zeroes 0..0x17). */
};

struct GfxQuad { /* Highfleet 1.163 HGE quad/sprite render record - the class the Gfx_Quad* helpers and HGE's quad draw slot +0x2e0 operate on. 424 bytes (0x1A8): New(0x1a8) at 0x140179245 (URSprite_EnsureCreated 0x140179220) and ~29 more New(0x1a8) sites in the first 200 lines alone of setupVideoTask? 0x1402e7760 whose result goes to the constructor 0x140171d50 and into globals such as DAT_14000ee20/DAT_14800ebc8; the derived hgeAnimation object is New(0x1c8) (0x140178d50) and starts its own fields at +0x1A8 (hgeAnimation_Constructor 0x14016ce10 stores +0x1a8/0x1ac/0x1b0/0x1b4/0x1b8/0x1bc/0x1c0). This is NOT /_Sprite/Sprite: that class is a separate ISerializable root that happens to be the same 424 bytes. */
    struct GfxQuadCorner corners[4]; /* Four 0x58-byte corners at +0, +0x58, +0xb0, +0x108 (corner 3 ends exactly at +0x160). Stride proven three ways: IMUL R8,RAX,0x58 in Gfx_QuadSetCornerField8 0x140172ee9 and setSpriteFields 0x140172ae9, the 'all four' stores at +8/+0x60/+0xb8/+0x110 (0x140172ef3..0x140172f09), and the anchored pair (0x1c, 0x74 = 0x58+0x1c) swapped by Gfx_QuadSetFlip 0x140172bbb. */
    void *texture; /* 8-byte texture/resource pointer: MOV qword [RBX+0x160],RDI at 0x140171ea6 stores the constructor's second argument. Read back as an object and used for a virtual call at vtable+0x10 by handleAmmoInBattle? 0x14004bed0 (dumps/Body.md:10695). No composite for that object exists, hence void *. */
    int blendState; /* 4-byte render state handed to Render_SetBlendState: Gfx_SubmitQuadA 0x140085f40 does Render_SetBlendState(this, *(undefined4 *)(quad+0x168)). Constructor default 2 (MOV qword [RBX+0x168],0x2 at 0x1401720b7); setupVideoTask? 0x1402e7760 sets 0 for sign_targeting. Not an enum: only values 0, 2 and 4 are evidenced. */
    undefined field3_0x16c[4]; /* 4 bytes cleared by the constructor's 8-byte store at +0x168 (0x1401720b7) and set to 0x3f800000 (1.0f) by setupVideoTask? 0x1402e7760 for many sign sprites (e.g. DAT_14800ebc8, DAT_14800eb58). No reader found: the value is written as float bits but the role is unproven, so it is not named. */
    float rectX; /* Frame rect origin X in texture pixels: MOVSS [RBX+0x170],XMM12 at 0x140171dfa stores the constructor's third float argument (XMM2), and hgeSprite_SetFrame 0x14016cfa0 adds frame*extentX to it to pick the column. The three X coordinates of the three rects are contiguous (SoA), the three Y coordinates follow. */
    float rect1X; /* X of alternative rect 1: MOVSS [RBX+0x174],XMM14 at 0x140171e0c (constructor argument 7). Its uv set is uvRect1 (+0x24 of every corner). */
    float rect2X; /* X of alternative rect 2: MOVSS [RBX+0x178],XMM11 at 0x140171e1e (constructor argument 9). Its uv set is uvRect2 (+0x34 of every corner). */
    float rectY; /* Frame rect origin Y: MOVSS [RBX+0x17c],XMM13 at 0x140171e03 (constructor argument 4). */
    float rect1Y; /* Y of alternative rect 1: MOVSS [RBX+0x180],XMM8 at 0x140171e15 (constructor argument 8). */
    float rect2Y; /* Y of alternative rect 2: MOVSS [RBX+0x184],XMM9 at 0x140171e27 (constructor argument 10). */
    float extentX; /* Quad width in texture pixels: MOVSS [RBX+0x188],XMM6 at 0x140171dea (constructor argument 5). Read by Gfx_QuadSetGeometry 0x14017216b, Gfx_QuadPositionFromExtents 0x140172627, Gfx_QuadSetFlip 0x140172b25 and hgeSprite_SetFrame 0x14016cfe6. */
    float extentY; /* Quad height in texture pixels: MOVSS [RBX+0x18c],XMM7 at 0x140171df2 (constructor argument 6). Read by Gfx_QuadSetGeometry 0x140172178, Gfx_QuadPositionFromExtents 0x14017264f, Gfx_QuadSetFlip 0x140172b46. */
    float texWidth; /* Texture width as a float: the constructor converts the HGE vtable+0x318 query with CVTDQ2PS and stores it at 0x140171e58 (MOVSS [RBX+0x190],XMM0), falling back to 1.0f when the texture pointer is null (0x140171e8c). hgeSprite_SetFrame divides the uv by it (0x14016cfa0, float offset 400). */
    float texHeight; /* Texture height as a float, from the vtable+0x320 query (0x140171e7c convert, 0x140171e96 store); 1.0f fallback via the same null-texture branch. */
    float originX; /* Hot spot X in texture pixels, subtracted from every corner position: Gfx_QuadPositionFromExtents 0x1401725c4 (MOVSS XMM0,[RCX+0x198]) and Gfx_QuadSetGeometry 0x140172157. Gfx_QuadSetFlip 0x140172b25..0x140172b35 replaces it with extentX-originX while the horizontal mirror is applied. The constructor zeroes the pair with one 8-byte store (0x140171ebd). */
    float originY; /* Hot spot Y, partner of originX: read at 0x14017215f/0x1401725ce, mirrored by Gfx_QuadSetFlip 0x140172b46..0x140172b56. */
    byte flipX; /* Horizontal mirror flag. Gfx_QuadSetFlip reads it with CMP byte [RCX+0x1a0],0x0 at 0x140172b1c/0x140172b6a and inverts it with '(byte at 0x1a0) == 0' at 0x140172d..; hgeSprite_SetFrame zeroes both flag bytes with one 16-bit store (0x14016cf..); the constructor clears them with MOV word [RBX+0x1a0],AX at 0x140172ec4. */
    byte flipY; /* Vertical mirror flag: CMP byte [RCX+0x1a1],0x0 at 0x140172b3d/0x140172b8b, toggled at 0x140172d.. like flipX. */
    byte mirrored; /* Records that the hot spot currently holds mirror-applied coordinates: Gfx_QuadSetFlip reads it first (CMP byte [RCX+0x1a2],0x0 at 0x140172b10), undoes the stored mirror when set, then stores the new state (MOV byte [RCX+0x1a2],R9B at 0x140172b5e). Constructor clears it at 0x140172ecb. */
    undefined field19_0x1a3[5]; /* Last 5 bytes of the 0x1a8 allocation. No read or write found in any of the handlers (0x140171d50, 0x14016cfa0, 0x1401720e0, 0x140172550, 0x1401725c0, 0x140172aa0, 0x140172b10, 0x140172ee0) or in the derived animation, whose own fields start at +0x1a8. */
};

typedef struct HudMarker HudMarker, *PHudMarker;

struct HudMarker { /* Highfleet 1.163 HUD marker record used by the Hud_Marker* helpers. 24 bytes (0x18), proven twice. (a) Allocation: InitGlobal_BigRecordPool 0x140004210 passes element size EDX=0x18, count R8D=0x2ab980 and element constructor 0x1402ddab0 to the bulk-init 0x140334104 for the pool at 0x143faa680 (LEA RCX,[0x143faa680] at 0x140004232). (b) Use: the populated region is indexed as base + (type*40000 + count)*0x18 in Hud_RegisterMarkerForBody 0x14011c760, Hud_MarkerRenderLayers 0x1402fd1a0 and rep_1402cf1e0_Get_Profile? 0x1402fb161, the owner field base DAT_143faa688 is table base + 8, and the walkers advance 0x18 (ADD RSI,0x18 at 0x1402fb195, LEA RBX,[base + index*0x8] at 0x140301dd0). The element constructor 0x1402ddab0 initialises exactly +0, +8, +0x10 and +0x14, which fixes the four member offsets below. NOT /_Mark/Mark (584 bytes): Mark starts with the Node base and therefore a vptr at +0, while this record's first dword is a small integer kind compared with 1/2/4. */
    int type; /* Marker kind. Written as an immediate dword by the initialisers (MOV dword [RCX],0x1 at 0x1402e217e, 0x4 at 0x1402e219e, 0x2 at 0x1402e21e5) and compared against 1/2/4 by the renderers (CMP dword [RCX],0x2 at 0x1402e11fb, 0x1 at 0x1402e1146, 0x4 at 0x1402e1196) and by Hud_MarkerCheckChildFlag 0x1402dedd0. */
    undefined field1_0x4[4]; /* Hole. The pool element constructor 0x1402ddab0 initialises only +0x14 (MOV dword [RCX+0x14],0x3f800000), +0 (MOV dword [RCX],EAX), +8 (MOV qword [RCX+0x8],RAX) and +0x10 (MOV dword [RCX+0x10],EAX) with EAX=0, so +4 is never written by construction; no Hud_Marker* initialiser or reader touches it either. Role unknown. */
    struct Body *owner; /* Body the marker annotates: MOV qword [RCX+0x8],RDX in all three initialisers, and every reader treats it as a /_Body/Body - Hud_MarkerType1Render 0x1402e1140 passes it to Body_FindActiveAncestor and calls one of its vtable slots, Hud_MarkerType4Render 0x1402e1190 tests (owner+0x28 & 0x4000f), Hud_MarkerType2Render 0x1402e11f0 reads its CVec at +0x8c0, the two floats at +0x95c/+0x960, the flag byte at +0x928 and the floats at +0x980/+0x984/+0x988/+0x98c. The Body base class is independently proven by those vtable and field accesses, and every offset is inside Body's 0xa40 bytes. The +0x95c pair and the +0x980..0x98c values sit in Body's opaque 0x948..0x9b0 hole, are read here only as raw floats, and their roles (2D position / sprite extents) are hypotheses, not evidence. */
    int index; /* Child index used by type 2: zeroed by the initialisers (MOV dword [RCX+0x10],0x0 at 0x1402e2170/0x1402e2190/0x1402e21e0), bounds-checked against the owner's +0x8c0 vector and used as its index (MOVSXD RDX,dword [RBX+0x10] at 0x1402e123d). */
    float scale; /* Float scale: initialised to 1.0f (MOV dword [RCX+0x14],0x3f800000 at 0x1402e2177/0x1402e2197, MOVSS [RCX+0x14],XMM3 at 0x1402e21e0) and read as MOVSS XMM1,[RBX+0x14] at 0x1402e1279, then multiplied with the two floats at owner+0x980/+0x984 before the geometry call in Hud_MarkerType2Render. Those two owner floats are read only as raw floats and their role is not proven. */
};

typedef struct GUIVFTABLE GUIVFTABLE, *PGUIVFTABLE;

struct GUIVFTABLE { /* Gui's vtable: Body's 88 slots (0x000-0x2BF) followed by Gui's own 19 slots (0x2C0-0x357), 107 slots in all. The composite used to end at 0x350 because BodyVFTABLE was one slot short; the slot at 0x350 (0x14012E7E0) is a real code pointer and the table ends at +0x358, where a RTTI locator pointer follows. */
    struct BodyVFTABLE bodyVfTable;
    pointer field1_0x2c0;
    pointer field2_0x2c8;
    pointer field3_0x2d0;
    pointer field4_0x2d8;
    pointer field5_0x2e0;
    pointer SetTextAndValue;
    pointer SetValue;
    pointer GetValue;
    pointer field9_0x300;
    pointer field10_0x308;
    pointer field11_0x310;
    pointer field12_0x318;
    pointer field13_0x320;
    pointer field14_0x328;
    pointer field15_0x330;
    pointer field16_0x338;
    pointer field17_0x340;
    pointer field18_0x348;
    pointer field19_0x350;
};

typedef struct Intel Intel, *PIntel;

struct Intel { /* Highfleet 1.163 intel/contact record (.?AVIntel@@), 440 bytes (0x1B8). Size from the two allocation sites, Escadra_AddIntelEntry 0x1400eb460 and Escadra_GetOrCreateIntelEntry 0x1400eab10, both of which do New(0x1b8) and then inline the constructor (ISerializable::ISerializable, IntelVFTABLE 0x14035dff8, Intel_InitBaseFields 0x1400f7db0); the highest own write is the trailing qword at 0x1B0. Base ISerializable: every constructor starts with ISerializable::ISerializable, Intel_Destructor 0x1400e5040 ends with ISerializable_Destructor, the vtable has exactly the 8-slot ISerializable shape (slot 8 is data 0x14037d7b8), and Intel_InitBaseFields stores class code 0x203 = CODE_INTEL = CODE_ISERIALIZABLE(3) | 0x200 at +0x28. Members come from the ordinary slot-7 property registrar 0x140100f10 (27 registrations, keys m_mark.id .. m_rout); the "INTEL_INIT" record read from the named-object registry 0x140054020 only supplies the three intelInit* fields. */
    struct ISerializable base; /* Inherited prefix, 72 = 0x48. Parent proven four ways: Intel_Constructor 0x1400e3e30 and Intel_CopyConstructor 0x1400e3ce0 both call ISerializable::ISerializable first and then install IntelVFTABLE 0x14035dff8; the inlined constructors in Escadra_AddIntelEntry 0x1400eb460 and Escadra_GetOrCreateIntelEntry 0x1400eab10 do the same; Intel_Destructor 0x1400e5040 ends with ISerializable_Destructor; the class code is CODE_INTEL 0x203. This covers the vtable pointer and the name/code/property-list block at 0x08..0x48. */
    struct Link mark; /* serialized as m_mark.id - the I64Property bound to this+0x58, which is Link.id. Link to the object the intel was gathered on: Escadra_GetOrCreateIntelEntry 0x1400eab10 ends its fill with SetLink(this+0x48, observedNode), Escadra_AddIntelEntry 0x1400eb460 reassigns it with ReassignLinkNode, and Mark::Mark_UpdateIntel 0x140119140 reads the node at +0x50 and calls its vtable +0x178 visibility hook. Intel_Destructor 0x1400e5040 releases it through freeLinkMemory_. */
    struct Link field2_0x60; /* Second embedded Link (the ctor installs LinkVFTABLE at +0x60). No function that names IntelVFTABLE 0x14035dff8 - the two constructors, two escadra entry points and the destructor - assigns it in 1.163, so it is always empty, yet Intel_Destructor 0x1400e5040 still releases its node through node->vfTable[9]. Referent unknown, so it stays unnamed. */
    float age; /* serialized as m_age (FProperty at this+0x78). Aged by Mark::Mark_UpdateIntel 0x140119140 (+= elapsed hours each frame) and compared against m_age_max to expire the contact. */
    float ageMax; /* serialized as m_age_max (FProperty at this+0x7c). Default 21600.0 (0x46a8c000 = 6 game hours), set by Intel_InitBaseFields 0x1400f7db0; the 4th argument of Escadra_GetOrCreateIntelEntry 0x1400eab10 overwrites it. Mark::Mark_UpdateIntel drops the contact once m_age >= m_age_max. */
    byte isNew; /* Not serialized. Set to 1 when the record is filled (Escadra_GetOrCreateIntelEntry 0x1400eab10), read by Mark::Mark_UpdateIntel 0x140119140 as the 'contact not yet handed out' flag - when it is non-zero the record is pushed into every escadra that detects the mark and the byte is then cleared - and cleared again at the end of Escadra_AddIntelEntry 0x1400eb460. */
    undefined field6_0x81[3]; /* Three flag bytes with no serializer key. Escadra_GetOrCreateIntelEntry 0x1400eab10 writes 0x81 = its 10th argument, 0x82 = 1 and 0x83 = ((m_age == DAT_1403524ec) || DAT_1403605f8 < m_age)), and Escadra_AddIntelEntry 0x1400eb460 zeroes 0x81/0x82 on the reused entry. No reader was found, so they stay raw rather than guessed. */
    int nukesLaunched; /* serialized as m_nukes_launched (IProperty at this+0x84): the registrar block is emitted last, after m_radiogramm_id. Zeroed by Intel_InitBaseFields 0x1400f7db0 and copied by Intel_CopyAssign 0x1400e5b30. */
    int type; /* serialized as m_type (IProperty at this+0x88). Values proven in code: 2 selects polygon mode in Intel_RecomputeCentroid 0x1400ec290 (it writes the centroid to +0xb8 only then), and Mark::Mark_UpdateIntel 0x140119140 treats 1 and >3 specially (1 keeps a node-less contact alive, >3 with no node drops it). */
    undefined field9_0x8c[4]; /* Alignment between m_type and m_name; not written by Intel_InitBaseFields 0x1400f7db0, the constructors or the copy assignment. */
    struct EscadraName name; /* serialized as m_name (SProperty at this+0x90; the registrar inlines the SSO copy reading the length at +0xa0 and the capacity at +0xa8). Initialised empty by Intel_InitBaseFields 0x1400f7db0 and released by Intel_Destructor 0x1400e5040. */
    struct Vec2 position; /* serialized as m_position.x / m_position.y (two FProperties bound to this+0xb0 and this+0xb4). Copied as one qword by Intel_CopyAssign 0x1400e5b30 - the reported position of the contact. */
    struct Vec2 mypos; /* serialized as m_mypos.x / m_mypos.y (FProperties at this+0xb8/0xbc). Recomputed, not reported: Escadra_GetOrCreateIntelEntry 0x1400eab10 seeds it from the observed object's +0x150 and Intel_RecomputeCentroid 0x1400ec290 overwrites it with the polygon vertex average when m_type == 2. */
    float direction; /* serialized as m_direction (FProperty at this+0xc0). Default -1.0f (0xbf800000) from Intel_InitBaseFields 0x1400f7db0. */
    undefined field14_0xc4[4]; /* Alignment before the polygon list; untouched by every Intel member function examined. */
    struct SentinelList<Intel_polygon> polygons; /* Not serialized - a runtime container. Head at 0xc8, count at 0xd0 (the ISerializable-stride view shows them as propertyCount and the following qword). Cells are New(0x40) with the Intel_polygon payload inline (IntelPolygonList_AppendCopy 0x1400fde10, Intel_CopyAssign 0x1400e5b30); Intel_RecomputeCentroid 0x1400ec290 averages every vertex to get m_mypos; Intel_Destructor 0x1400e5040 tears the cells down. */
    float course; /* serialized as m_course (FProperty at this+0xd8). */
    float firepower; /* serialized as m_firepower (FProperty at this+0xdc). */
    float velocity; /* serialized as m_velocity (FProperty at this+0xe0). */
    float altitude; /* serialized as m_altitude (FProperty at this+0xe4). */
    float range; /* serialized as m_range (FProperty at this+0xe8). */
    float fuelTotal; /* serialized as m_fuel_total (FProperty at this+0xec). */
    float fuelCapacity; /* serialized as m_fuel_capacity (FProperty at this+0xf0). */
    float radFreq; /* serialized as m_rad_freq (FProperty at this+0xf4): radio frequency of the broadcast described by the m_rad_* block, the same layout Mark uses for its own m_rad_* fields. */
    struct EscadraName radText; /* serialized as m_rad_text (SProperty at this+0xf8; the registrar reads the length at 0x108 and the capacity at 0x110). Initialised and released like name. */
    byte radEncrypted; /* serialized as m_rad_encrypted (BProperty at this+0x118). Raw flag byte, not a bool: the registrar loads it with a one-byte MOV and Intel_CopyAssign 0x1400e5b30 copies a byte. */
    undefined field26_0x119[7]; /* Tail of the BProperty block up to m_extra; not written by any Intel function. */
    struct EscadraName extra; /* serialized as m_extra (SProperty at this+0x120; length at 0x130, capacity at 0x138). */
    int size; /* serialized as m_size (IProperty at this+0x140). */
    float radius; /* serialized as m_radius (FProperty at this+0x144) - the contact's detection/drawing radius. */
    int elintLevel; /* serialized as m_elint_level (IProperty at this+0x148): the ELINT band the contact was detected in. */
    int radiogrammId; /* serialized as m_radiogramm_id (IProperty at this+0x14c; the decompiler prints the registrar's this+offset as (longlong)&record[4].code + 4). It is also the duplicate key: Escadra_AddIntelEntry 0x1400eb460 matches an existing entry on this dword before creating a new record. The double m is the game's spelling. */
    undefined rout[24]; /* serialized as m_rout through the 24-byte vector header (begin/end/capacity_end) and the 0x38-byte vectorVectorsProperty class (kind 0xd), i.e. a std::vector of std::vector. Element type is not recovered - nothing writes or reads this vector in 1.163 outside the serializer - so the header stays raw. */
    undefined field33_0x168[24]; /* A second 24-byte vector header, never serialized: Intel_CopyAssign 0x1400e5b30 skips 0x168 and Intel_Destructor 0x1400e5040 releases it with Vector_FreeStride12 (12-byte elements, so not Vec2 and not a pointer array). Element type unknown - left raw. */
    int intelInitId; /* Id returned by the named-object registry when the "INTEL_INIT" prototype is registered: Intel_InitBaseFields 0x1400f7db0 does MOV ECX,[RAX]; MOV [RDI+0x180],ECX on the handle returned from 0x140054020. Same trio as Mark's markInitId/Name/Kind. No serializer key. */
    undefined field35_0x184[4]; /* Gap between the registry id and the copied key string; zeroed by the constructor, never read. */
    struct EscadraName intelInitName; /* EscadraName copy of the registration key: Intel_InitBaseFields 0x1400f7db0 calls stringCopyWithMemoryFree 0x140017d90 with destination this+0x188 and source handle+8, and Intel_Destructor 0x1400e5040 releases it through the EscadraName destructor 0x140017c90 (called with this+0x180 because that helper's string starts 8 bytes in). Holds "INTEL_INIT" for every Intel; no serializer key. */
    int intelInitKind; /* Tag dword of the registration handle (handle+0x28), stored by Intel_InitBaseFields 0x1400f7db0 as MOV EAX,[RBX+0x28]; MOV [RDI+0x1a8],EAX. Intel passes 1 as the registration's 4th argument, so this is always 1 here (Mark passes 0). hypothesis: a registry kind tag; not serialized. */
    undefined field38_0x1ac[4]; /* Alignment before the trailing qword; zeroed by the constructor only. */
    undefined field39_0x1b0[8]; /* Trailing qword of the 0x1b8 allocation: zeroed by Intel_InitBaseFields 0x1400f7db0, not copied by Intel_CopyAssign 0x1400e5b30 and not read anywhere. hypothesis: an unused/parked member. */
};

typedef struct JointVFTABLE JointVFTABLE, *PJointVFTABLE;

struct JointVFTABLE { /* Joint vtable at 0x140368ba8: the eight ISerializable slots (overridden slots: destructor 0x140192e40, SerializeHeader 0x1401943b0, per-key deserialize 0x140193160, SetClassInfo 0x140194040) followed by one extra slot at +0x40 = Joint_Relink 0x140194080, which Node::Relink 0x140280c70 calls for every element of Node.joints. Slots stay /pointer in this pass, as everywhere else. */
    struct ISerializableVFTABLE iSerializableVfTable;
    pointer relink; /* slot 8 = Joint_Relink 0x140194080 (Node::Relink 0x140280c70 calls [vfTable+0x40] per joint; instructions 0x140280d80-0x140280d98). Re-resolves m_master, m_A and m_B by id after loading. */
};

typedef struct KeyBinding KeyBinding, *PKeyBinding;

struct KeyBinding { /* Highfleet 1.163 key-binding table (.?AVKeyBinding@@), 88 bytes (0x58). Size from its scalar-deleting destructor KeyBinding_ScalarDeletingDestructor 0x140185e20, whose delete stub has MOV EDX,0x58 (operator delete(this, 0x58)) - there is no New() immediate because the only instance is the static global at 0x1439e93a0, constructed by InitGlobal_KeyBindingLink 0x140002bf0. Base ISerializable: that initialiser runs ISerializable::ISerializable first and then installs the KeyBinding vtable 0x140368458, an 8-slot ISerializable-shaped table, and the destructor tail-jumps into the base destructor 0x14018f7d0. Own region is a single 16-byte std::map header. Slot 7 of the table is the shared generic registrar 0x1401924e0, which registers only the inherited m_classname/m_code pair, so the class serializes nothing of its own. */
    struct ISerializable base; /* Inherited prefix, 72 = 0x48. InitGlobal_KeyBindingLink 0x140002bf0 casts the global 0x1439e93a0 to ISerializable and calls ISerializable::ISerializable before overwriting the vtable with 0x140368458; KeyBinding_ScalarDeletingDestructor 0x140185e20 ends by jumping to 0x14018f7d0, the base destructor. Slot 7 of the table is 0x1401924e0, the shared generic AddProperty that registers only the inherited m_classname (this+0x08) and m_code (this+0x28) pair, so the class has no serialized members of its own - the reason the RTTI .?AVKeyBinding@@ record carries an empty property list. */
    undefined bindings[16]; /* MSVC std::map header: head node pointer at 0x48, element count at 0x50. InitGlobal_KeyBindingLink 0x140002bf0 nulls both (the saved symbol names them 'binding' and DAT_1439e93f0) and then allocates the head with New(0x28), self-linking it and storing 0x101 at +0x18 (red-black colour 1 = black, isnil 1). Filled by SetDefaultKeyBindings 0x14018d3d0, cleared by KeyBindings_ResetAll 0x14018d2a0, read by Gui_UpdateKeyBindingLabel 0x14012db90, and destroyed by KeyBinding_Destructor 0x1401859b0, which walks the tree deleting each node with operator delete(0x28). Key and value types are not recovered, so the header stays raw. */
};

typedef struct LastPlayerPosData LastPlayerPosData, *PLastPlayerPosData;

struct LastPlayerPosData { /* Highfleet 1.163 last-known-position record: ISerializable -> LastPlayerPosData, 112 bytes (0x70). Size from DynNewSerializable 0x1402024e0 (New(0x70) immediately before LastPlayerPosData_Constructor 0x1400e40d0); class code 0x100003 = CODE_LASTPLAYERPOSDATA. Own region 0x48..0x70, fully covered by the four serializer registrations of 0x140101a20 plus the Link and the trailing pad. It is the element type of Escadra's vecLastPlayerPositions (Escadra+0x550), whose copy path allocates one New(0x70) record per element (Escadra_CopyFrom 0x1400e5530). */
    struct ISerializable base; /* Inherited prefix, 72 = 0x48. All three constructors (0x1400e40d0 default, 0x1400e4010 from a node, 0x1400e3f60 copy) start with ISerializable::ISerializable and never call Node::Node; the scalar-deleting destructor 0x1400e7e00 ends with ISerializable_Destructor. Class code is 1048579 = 0x100003 = CODE_ISERIALIZABLE (3) plus the 0x100000 bit, and the vtable 0x14035dfa0 has exactly the 8-slot ISerializable shape (the following qword at 0x14035dfe0 = 0x14037dcd0 is not a method). DynNewSerializable 0x1402024e0 allocates New(0x70) for it. */
    struct Link escadra; /* Serialized only through its id at +0x58 (I64Property 'escadraId'), which is Link.id, so this is a Link: all three constructors store LinkVFTABLE at 0x48, the copy constructor ReassignLinkNode()s it, and LastPlayerPosData_ScalarDeletingDestructor 0x1400e7e00 frees it through freeLinkMemory_. */
    struct Vec2 lastPosition; /* serialized as lastPosition.x / lastPosition.y (FProperties at this+0x60 and this+0x64). LastPlayerPosData_ConstructorFromLink 0x1400e4010 copies the qword at the source node's +0x150, which is Mark.m_position, so the pair is one Vec2. */
    float lastPositionTime; /* serialized as lastPositionTime (FProperty at this+0x68). 0x1400e4010 stores the global hourCount_ converted to float here; the copy constructor copies the dword. */
    undefined field4_0x6c[4]; /* Trailing 4 bytes of the New(0x70) allocation; no constructor, serializer key or reader touches 0x6c. */
};

typedef struct Location Location, *PLocation;

struct Location { /* Highfleet 1.163 city/location record: ISerializable -> Node -> Mark -> Location, 880 bytes (0x370). Parent Mark and size proven by constructor 0x1400e4460 + DynNewSerializable 0x1402024e0 (New(0x370), class code 199 = CODE_LOCATION = 0x47|0x80), by the destructor chain into Mark_Destructor 0x1400e5340 and by the MarkVFTABLE-shaped vtable 0x14035e670. The whole own region 0x248..0x370 is named: 40 serializer registrations in 0x140102320 collapse to 36 serialized members (the four towerPositions and two towerCorrectIndexes elements become arrays, m_items the list header at 0x338 and m_feodal.id the id inside the Link at 0x2b8), and Location_InitBaseFields 0x1400f80d0, Location_CopyConstructor 0x1400e41f0, Location_ScalarDeletingDestructor 0x1400e7e80, Location_SeedRandoms 0x140110340, Location_CreateMapGuiNode 0x1400ea6e0, Generate_Cities_ 0x140200fd0 and AddAmmoToLocation 0x140110470 give the rest. The 1.151-era layout inlined Node's members from 0x0 and put real members at the wrong offsets; none of it is reused. */
    struct Mark base; /* Inherited prefix, 584 = 0x248. Parent proven three ways: Location's constructor 0x1400e4460 first calls Mark::Mark 0x1400e46f0 and only then installs LocationVFTABLE 0x14035e670; Location_ScalarDeletingDestructor 0x1400e7e80 ends by calling Mark_Destructor 0x1400e5340; DynNewSerializable 0x1402024e0 allocates New(0x370) for class code 199 = CODE_LOCATION, which is Mark's 0x47 plus the 0x80 inheritance bit. The vtable is MarkVFTABLE-shaped: its slots 8+ are Node's shared implementations (0x14035e6b0 = 0x1402805e0 = Mark slot 8), and every own member starts at 0x248. */
    float citysize; /* serialized as m_citysize (FProperty bound to this+0x248 by the Location register-properties override 0x140102320 = LocationVFTABLE 0x14035e670 slot 7, 40 registrations). Generate_Cities_ 0x140200fd0 stores its city-size argument here and derives m_population/m_population_init from it. */
    float population; /* serialized as m_population (FProperty at this+0x24c). Generate_Cities_ 0x140200fd0 sets it to citysize * DAT_140354880, the same value it writes to m_population_init. */
    float populationInit; /* serialized as m_population_init (FProperty at this+0x250). Generate_Cities_ 0x140200fd0 initialises it to the same value as m_population, so the split is hypothesis: m_population_init is the map-generation value, m_population the live one. */
    int production; /* serialized as m_production (IProperty at this+0x254). Generate_Cities_ 0x140200fd0 zeroes it for every generated city. */
    byte bonus; /* serialized as m_bonus (BProperty at this+0x258); raw flag byte, cleared by Location_InitBaseFields 0x1400f80d0 (MOV byte [RDI+0x258],0). */
    undefined field6_0x259[3]; /* Unidentified 3 bytes between m_bonus and m_bonus_type; no registration, initialiser, copy or reader touches 0x259..0x25c. */
    int bonusType; /* serialized as m_bonus_type (IProperty at this+0x25c). The 1.151 layout called this dword city_type and the tutorial-setup annotation says the same dword is written as a city type; the serializer key of this build is m_bonus_type, so that is the name kept - hypothesis: the city's special-type code, i.e. which bonus it offers. Zeroed by Location_InitBaseFields 0x1400f80d0 through the qword store at 0x25c. */
    float intelData; /* serialized as m_intel_data (FProperty at this+0x260); part of the same qword store in 0x1400f80d0. */
    byte noRest; /* serialized as m_no_rest (BProperty at this+0x264); raw flag byte, cleared by 0x1400f80d0. */
    undefined field10_0x265[3]; /* Unidentified 3 bytes between m_no_rest and the dword at 0x268; no access at all. */
    undefined field11_0x268[4]; /* Unidentified 4 bytes. Location_InitBaseFields 0x1400f80d0 zeroes the dword at 0x268, but no serializer key binds it, Location_CopyConstructor 0x1400e41f0 does not copy it and no reader was found. */
    float fuel; /* serialized as m_fuel (FProperty at this+0x26c). Generate_Cities_ 0x140200fd0 sets it to its y_ argument * DAT_140352844, the same value as m_fuel_capacity. */
    float fuelCapacity; /* serialized as m_fuel_capacity (FProperty at this+0x270); Generate_Cities_ 0x140200fd0 initialises it to the same value as m_fuel. */
    float fuelGranted; /* serialized as m_fuel_granted (FProperty at this+0x274); zeroed together with m_repair_capacity by the qword store at 0x274 in 0x1400f80d0. */
    float repairCapacity; /* serialized as m_repair_capacity (FProperty at this+0x278). Generate_Cities_ 0x140200fd0 stores its 4th float argument here. */
    byte supplies; /* serialized as m_supplies (BProperty at this+0x27c); default 1 - 0x1400f80d0 writes the word 0x0101 at 0x27c, covering m_supplies and m_shipworks. */
    byte shipworks; /* serialized as m_shipworks (BProperty at this+0x27d); default 1 from the same word store. */
    undefined field18_0x27e[2]; /* Unidentified 2 bytes between the two flag bytes and m_aad. */
    int aad; /* serialized as m_aad (IProperty at this+0x280); zeroed by 0x1400f80d0. hypothesis: the anti-aircraft defence strength of the city (AADefence is a separate class). */
    undefined field20_0x284[4]; /* Unidentified 4 bytes between m_aad and the seria file name. */
    struct EscadraName seriaFileName; /* Name of the location's serialized data file; not registered with the serializer. Location_InitBaseFields 0x1400f80d0 CopyString()s the literal "City_generated.seria" into this EscadraName (buffer 0x288, length 0x298, capacity 0x2a0), Generate_Cities_ 0x140200fd0 overwrites it from its seriaName argument, and Location_ScalarDeletingDestructor 0x1400e7e80 frees the buffer. */
    int seed; /* serialized as m_seed (IProperty at this+0x2a8). Location_SeedRandoms 0x140110340 stores its seed argument here and then reseeds HGE with it to draw m_l1 and m_hill deterministically. */
    float l1; /* serialized as m_l1 (FProperty at this+0x2ac): Random_Float(200, 800) per Location_SeedRandoms 0x140110340 (DAT_14035282c..DAT_1403524e4). The key gives no meaning; hypothesis: a terrain/level height. */
    float hill; /* serialized as m_hill (FProperty at this+0x2b0): Random_Float(0, FLOAT_1403524d8) from Location_SeedRandoms 0x140110340; hypothesis: hill height of the city tile. */
    undefined field25_0x2b4[4]; /* Unidentified 4 bytes that align the following Link to 8. */
    struct Link feodal; /* Serialized only through its id at +0x2c8 (I64Property 'm_feodal.id'), which is why this is a Link: Link.id sits at +0x10. Location_CopyConstructor 0x1400e41f0 stores LinkVFTABLE at 0x2b8 and ReassignLinkNode()s it; Location_InitBaseFields 0x1400f80d0 SetLink()s it to 0; Location_ScalarDeletingDestructor 0x1400e7e80 frees it through freeLinkMemory_. hypothesis: the city's feudal owner node. */
    struct Link mapGuiNode; /* Runtime-only Link (no serializer key). Location_CreateMapGuiNode 0x1400ea6e0 tests its node pointer at +0x2d8 for null, creates the MAP_LOCATION GUI node with New(0xe70) and then SetLink()s it here, so the Link points at the city's map GUI node; Location_ScalarDeletingDestructor frees it. */
    int discovered; /* serialized as m_discovered (IProperty at this+0x2e8); Location_InitBaseFields 0x1400f80d0 zeroes it. */
    byte visited; /* serialized as m_visited (BProperty at this+0x2ec); cleared by the word store at 0x2ec in 0x1400f80d0. */
    byte npcsKnown; /* serialized as m_npcs_known (BProperty at this+0x2ed); same word store. */
    undefined field31_0x2ee[2]; /* Unidentified 2 bytes between the two flag bytes and m_endwar_icons. */
    int endwarIcons; /* serialized as m_endwar_icons (IProperty at this+0x2f0); zeroed together with m_discontent by the qword store at 0x2f0 in 0x1400f80d0. */
    float discontent; /* serialized as m_discontent (FProperty at this+0x2f4). */
    float treasonThreshold; /* serialized as m_treason_threshold (FProperty at this+0x2f8). */
    byte autoloot; /* serialized as m_autoloot (BProperty at this+0x2fc); cleared by 0x1400f80d0. */
    undefined field36_0x2fd[3]; /* Unidentified 3 bytes between m_autoloot and m_radiation. */
    float radiation; /* serialized as m_radiation (FProperty at this+0x300): Random_Float(DAT_1403546b0, DAT_1403546d8) in both Location_InitBaseFields 0x1400f80d0 and Location_SeedRandoms 0x140110340. */
    byte ruinedRescue; /* serialized as m_ruined_rescue (BProperty at this+0x304); 0x1400f80d0 sets the three ruined flags with one 0x01010101 store at 0x304. */
    byte ruinedFuel; /* serialized as m_ruined_fuel (BProperty at this+0x305); same 0x01010101 store. */
    byte ruinedScavenge; /* serialized as m_ruined_scavenge (BProperty at this+0x306); same 0x01010101 store. */
    byte damaged; /* serialized as m_damaged (BProperty at this+0x307); the same dword store leaves this byte 0 while setting the three ruined flags to 1, so the defaults are 1/1/1/0. */
    undefined field42_0x308[24]; /* Runtime container, 24 bytes. Location_CopyConstructor 0x1400e41f0 zeroes begin/end/capacityEnd at 0x308/0x310/0x318 and Location_ScalarDeletingDestructor 0x1400e7e80 destroys it through the out-of-line helper 0x140004d90 (called with a Link ** argument). No serializer key binds it and no reader was found, so the element type is unknown. */
    undefined field43_0x320[24]; /* Second runtime container, 24 bytes. Zeroed at 0x320/0x328/0x330 by Location_CopyConstructor 0x1400e41f0 and destroyed through 0x140004d90 in Location_ScalarDeletingDestructor 0x1400e7e80. No serializer key and no reader, element type unknown. */
    struct SentinelList<Item> items; /* serialized as m_items through the intrusive-list property class (New(0x38) with vtable PTR_LAB_140354b38 and kind code 4 - the same class Mark's m_intels uses). The head at 0x338 points at a New(0x18) self-linked sentinel cell and the count at 0x340 is adjusted per element: AddAmmoToLocation 0x140110470 walks the cells as DLL<Item>, creates New(0x50) Items and decrements the count when an entry empties; Location_ScalarDeletingDestructor 0x1400e7e80 destroys each cell's data through its deleting destructor. */
    struct Node *worldTrade; /* serialized as m_world_trade (OProperty, kind 3, bound to this+0x348). Read as a node pointer: Body_IsFromCurrentLocation 0x140049540 falls back to GlobalNodeElectricBoogaloo when CURRENT_LOCATION+0x348 is null and otherwise compares it with the body's master node (+0x88). Owned - Location_ScalarDeletingDestructor 0x1400e7e80 destroys it through its deleting destructor. The static type is inferred from those two uses (hypothesis: Node or a Node child). */
    undefined field46_0x350[4]; /* Unidentified 4 bytes; 0x1400f80d0 zeroes the qword at 0x350 together with towerPositions[0] at 0x354. */
    float towerPositions[4]; /* serialized as towerPositions[0..3] (four FProperties at this+0x354, +0x358, +0x35c, +0x360); zeroed by the qword stores at 0x350/0x358 and the dword store at 0x360 in 0x1400f80d0. */
    int towerCorrectIndexes[2]; /* serialized as towerCorrectIndexes[0..1] (two IProperties at this+0x364 and this+0x368); 0x1400f80d0 zeroes both with one qword store. */
    float towerDist; /* serialized as towerDist (FProperty at this+0x36c). Last member: 0x36c + 4 = 0x370, exactly the New(0x370) size DynNewSerializable allocates for CODE_LOCATION. */
};

typedef struct LocationVFTABLE LocationVFTABLE, *PLocationVFTABLE;

struct LocationVFTABLE {
    struct MarkVFTABLE MarkVfTable;
    pointer field1_0x188;
};

typedef struct MapShipBody MapShipBody, *PMapShipBody;

struct MapShipBody { /* Highfleet 1.163 strategic-map ship body (.?AVMapShipBody@@), 2656 bytes (0xA60). Size from its scalar-deleting destructor MapShipBody_ScalarDeletingDtor 0x1400e8140, whose delete stub has MOV EDX,0xa60; the same destructor also fixes the layout, because it releases a Link at +0xa48 and then chains Body_Destructor 0x1400174d0, so the base is Body (2624 = 0xA40). Bodies are created by the inlined sequence inside the map-ship build loop at 0x1400fe400: MOV ECX,0xa60 + New at 0x1400fe6b7, Body::Body_Constructor 0x140015ed0 at 0x1400fe6da, then the MapShipBody vtable PTR_MapShipBody_ScalarDeletingDtor_14035e1d0 and SetLink(body+0xa48, node) at 0x1400fe711 (LEA RCX,[R14+0xa48] at 0x1400fe6ea). Everything below 0xA40 is Body's own extent (written there: +0x8f8, +0x90c, +0x920/+0x924 are Body fields) and is not re-listed here. */
    struct Body base; /* Inherited prefix, 2624 = 0xA40 (the 1.163 Body allocation size - DynNewSerializable 0x1402024e0 allocates Body as New(0xa40)). Parent proven by MapShipBody_ScalarDeletingDtor 0x1400e8140, which destroys the +0xa48 Link and then calls Body_Destructor 0x1400174d0, and by the constructor sequence, which calls Body::Body_Constructor and only then installs PTR_MapShipBody_ScalarDeletingDtor_14035e1d0. */
    undefined field1_0xa40[8]; /* Own qword at the very start of the MapShipBody region: zeroed by the constructor (the ISerializable-stride view shows it as field 0xa40 = 0) and never otherwise written or read. hypothesis: a pointer or count cleared at construction. */
    struct Link mark; /* hypothesis: Link to the Mark this map ship represents. Set right after construction by SetLink 0x140194de0 at 0x1400fe711 (LEA RCX,[R14+0xa48]) to the source record's node at +0x68; released by MapShipBody_ScalarDeletingDtor 0x1400e8140 through freeLinkMemory_ 0x140194d20, which unlinks it from the node's Link list; and MapShipBody_GetAdjustedField90C 0x1400f5200 reads its node (+0xa50) to subtract that node's +0x168 (a Mark's m_altitude) from this+0x90c. Link ends exactly at the 0xA60 allocation size. */
};

typedef struct InnerMesh InnerMesh, *PInnerMesh;

typedef struct PhysicsFixture PhysicsFixture, *PPhysicsFixture;

struct PhysicsFixture {
    float mass;
    float field1_0x4;
    struct PhysicsFixture *next;
    struct InnerMesh *physics_body;
};

struct InnerMesh {
    uint field0_0x0;
    uint field1_0x4;
    undefined field2_0x8;
    undefined field3_0x9;
    undefined field4_0xa;
    undefined field5_0xb;
    float field6_0xc;
    float field7_0x10;
    float field8_0x14;
    float field9_0x18;
    float com_x?;
    float com_y?;
    float field12_0x24;
    float field13_0x28;
    float world_com_x?;
    float world_com_y?;
    uint field16_0x34;
    uint field17_0x38;
    undefined field18_0x3c;
    undefined field19_0x3d;
    undefined field20_0x3e;
    undefined field21_0x3f;
    float vel_x?;
    float vel_y?;
    float field24_0x48;
    undefined field25_0x4c;
    undefined field26_0x4d;
    undefined field27_0x4e;
    undefined field28_0x4f;
    undefined field29_0x50;
    undefined field30_0x51;
    undefined field31_0x52;
    undefined field32_0x53;
    undefined field33_0x54;
    undefined field34_0x55;
    undefined field35_0x56;
    undefined field36_0x57;
    undefined field37_0x58;
    undefined field38_0x59;
    undefined field39_0x5a;
    undefined field40_0x5b;
    undefined field41_0x5c;
    undefined field42_0x5d;
    undefined field43_0x5e;
    undefined field44_0x5f;
    undefined field45_0x60;
    undefined field46_0x61;
    undefined field47_0x62;
    undefined field48_0x63;
    undefined field49_0x64;
    undefined field50_0x65;
    undefined field51_0x66;
    undefined field52_0x67;
    undefined field53_0x68;
    undefined field54_0x69;
    undefined field55_0x6a;
    undefined field56_0x6b;
    undefined field57_0x6c;
    undefined field58_0x6d;
    undefined field59_0x6e;
    undefined field60_0x6f;
    struct PhysicsFixture *fixtures?;
    undefined field62_0x78;
    undefined field63_0x79;
    undefined field64_0x7a;
    undefined field65_0x7b;
    undefined field66_0x7c;
    undefined field67_0x7d;
    undefined field68_0x7e;
    undefined field69_0x7f;
    undefined field70_0x80;
    undefined field71_0x81;
    undefined field72_0x82;
    undefined field73_0x83;
    undefined field74_0x84;
    undefined field75_0x85;
    undefined field76_0x86;
    undefined field77_0x87;
    undefined field78_0x88;
    undefined field79_0x89;
    undefined field80_0x8a;
    undefined field81_0x8b;
    undefined field82_0x8c;
    undefined field83_0x8d;
    undefined field84_0x8e;
    undefined field85_0x8f;
    float mass;
    float inverse_mass?;
    float inertia?;
    float inverse_inertia;
};

typedef struct MissileVFTABLE MissileVFTABLE, *PMissileVFTABLE;

struct MissileVFTABLE {
    struct MarkVFTABLE markVFTABLE;
};

typedef struct ObjectsLibrary ObjectsLibrary, *PObjectsLibrary;

struct ObjectsLibrary { /* Singleton serializable object library with no members of its own: 72 bytes is exactly the inherited ISerializable prefix. PrepareMainLoop 0x1401ad5a0 allocates New(0x48) at 0x1401ad9c2 and runs ObjectsLibrary::ObjectsLibrary 0x140281500. Variant of the layout in Foundations.1.json for use after /_ISerializable/ISerializable has been extended to 0x48. */
    struct ISerializable base; /* ISerializable base and the whole object. ObjectsLibrary::ObjectsLibrary 0x140281500 runs ISerializable::ISerializable, installs Singleton<ObjectsLibrary>VFTABLE 0x140372f90 with classname "Singleton", switches to ObjectsLibraryVTABLE 0x140372fd8 with classname "ObjectsLibrary", then registers one VProperty "m_stats" bound to &StatListBase. Own vtable 0x140372fd8, 8 slots: 0 ObjectsLibrary_Destructor 0x140281aa0, 1 _guard_check_icall 0x140005e70, 2 ISerializable::Serialize 0x140190820, 3 ISerializable::Deserialize 0x14018fa40, 4 0x140192950, 5 0x1401922b0, 6 0x140281fa0, 7 StatList_RegisterProperties 0x140282140. */
};

typedef struct ObjectsLibraryVFTABLE ObjectsLibraryVFTABLE, *PObjectsLibraryVFTABLE;

struct ObjectsLibraryVFTABLE { /* 140345960 */
    pointer field0_0x0;
    pointer field1_0x8;
    pointer field2_0x10;
    pointer deserialize;
    pointer field4_0x20;
    pointer field5_0x28;
    pointer field6_0x30;
    pointer field7_0x38;
};

typedef struct Profile Profile, *PProfile;

struct Profile {
    struct ISerializable base; /* Non-virtual ISerializable base (65 B). Profile::Profile 0x140289530 calls ISerializable::ISerializable (0x14018f4e0) at 0x140289544 and installs the Profile vtable (0x1403736e8) at +0. Parent members are not inlined (plan rule 2). */
    struct Link links[4]; /* 4 x Link (0x18 B each) default-constructed by __eh_vector_constructor_iterator_(dst=this+0x48, elemSize=0x18, count=4, ctor=0x140185530, dtor=freeLinkMemory_ 0x140194d20) at 0x140289574; 4*0x18 = 0x60 fills 0x48..0xA8 exactly. 0x140185530 is the inline Link initialiser (LEA RAX,[0x140352310 LinkVFTABLE]; [rcx]=rax; [rcx+8]=0 node; [rcx+0x10]=0 id) also used by InitGlobal_LinkArray10 and InitGlobal_LinkPool1000. No serializer key binds these. */
    int nPlayers; /* Serialized as nPlayers (IProperty registered in serializeProfile_ 0x140297A60, bound to this+0xa8). Profile_Constructor 0x140293470 writes 1. */
    undefined field3_0xac[4]; /* Unclaimed 0xAC..0xB0. The ctor writes the float literal 30.0f here (MOV dword ptr [RSI+0xac],0x41f00000 at 0x14028957a) but no serializer key binds it, so the width is known and the type is not. */
    ulonglong m_id; /* Serialized as m_id through ui64Property: the registration takes a full QWORD from this+0xb0, so the repo's 64-bit width is confirmed against the stale saved 'int id'. Ctor zeroes the whole qword (param_1[0x16]=0). */
    undefined field5_0xb8[24]; /* Unclaimed 0xB8..0xD0; the ctor zeroes qwords at 0xB8/0xC0/0xC8. */
    struct EscadraName name; /* Serialized as m_name (SProperty; the codec reads the buffer at +0, the length at 0xE0 and the capacity at 0xE8). Ctor writes an empty SSO string: byte 0 at 0xD0, 0 at 0xE0, 0xF at 0xE8. */
    byte isDefault; /* Serialized as m_default through BProperty (the registration takes one byte from this+0xf0): a raw flag byte, not a bool. Named isDefault because 'default' is a C++ keyword. */
    undefined field8_0xf1[7]; /* Unclaimed 0xF1..0xF8. */
    struct EscadraName levelFile; /* Serialized as m_level_file (SProperty). Empty SSO string at ctor: 0 at 0xF8/0x108, capacity 0xF at 0x110. */
    float progress; /* Serialized as m_progress (FProperty). Ctor writes -1.0f (0xbf800000). */
    undefined field11_0x11c[4]; /* Unclaimed 0x11C..0x120. */
    struct EscadraName savename; /* Serialized as m_savename (SProperty). Empty SSO string at ctor: 0 at 0x120/0x130, capacity 0xF at 0x138. */
    struct EscadraName savetime; /* Serialized as m_savetime (SProperty). Empty SSO string at ctor: 0 at 0x140/0x150, capacity 0xF at 0x158. */
    float daytime; /* Serialized as m_daytime (FProperty); independent of the APP::DAY_TIME global that the same registration function serializes separately. Ctor writes 0. */
    byte easymode; /* Serialized as m_easymode (BProperty). The ctor clears 0x164/0x165 with one 16-bit store (*(undefined2*)(this+0x164)=0), i.e. two adjacent flag bytes. */
    byte hardmode; /* Serialized as m_hardmode (BProperty). */
    undefined field17_0x166[2]; /* Unclaimed 0x166..0x168. */
    struct EscadraName codename; /* Serialized as m_codename (SProperty). Empty SSO string at ctor: 0 at 0x168/0x178, capacity 0xF at 0x180. */
    float countdown; /* Serialized as m_countdown (FProperty). Ctor writes -1.0f. */
    float days; /* Serialized as m_days (FProperty). Ctor writes 0. */
    float daysFromEvent; /* Serialized as m_days_from_event (FProperty). Ctor writes -1.0f. The registration uses the decimal immediate 400 for the address. */
    undefined field22_0x194[4]; /* Unclaimed 0x194..0x198. */
    struct CVec<EscadraName> schedule; /* serialized as m_schedule through vsProperty (vtable 0x140373660). 24-byte CVec triple at 0x198/0x1A0/0x1A8 with 0x20-byte elements: vsProperty_ReadField 0x1401907e0 copy-constructs an EscadraName into end and then advances end by 0x20 */
    struct CVec<EscadraName> objectives; /* serialized as m_objectives through the same vsProperty codec as m_schedule: 24-byte CVec<EscadraName> triple at 0x1B0/0x1B8/0x1C0, 0x20-byte element stride */
    float enemyValue; /* Serialized as m_enemy_value (FProperty). Ctor writes -1.0f. */
    int scores; /* Serialized as m_scores (IProperty). The ctor clears 0x1CC and 0x1D0 with one qword store. */
    int scoresExpedition; /* Serialized as m_scores_expedition (IProperty). */
    int scoresMilitary; /* Serialized as m_scores_military (IProperty). The ctor clears 0x1D4/0x1D8 with one qword store. */
    int scoresSurvivors; /* Serialized as m_scores_survivors (IProperty). */
    undefined field30_0x1dc[28]; /* Unclaimed 0x1DC..0x1F8; the ctor writes byte 0 at 0x1DC and qwords 0 at 0x1E0/0x1E8/0x1F0. */
    struct CVec<ISerializable> escadras; /* Serialized as m_escadras (VProperty, object-pointer vector). 24-byte {begin,end,capacityEnd} header; element type ISerializable* per the repo. Ctor zeroes 0x1F8/0x200/0x208. */
    struct CVec<ISerializable> locations; /* Serialized as m_locations (VProperty). */
    struct CVec<ISerializable> missiles; /* Serialized as m_missiles (VProperty). */
    struct CVec<ISerializable> explosions; /* Serialized as m_explosions (VProperty). */
    struct CVec<ISerializable> designs; /* Serialized as m_designs (VProperty; the registration uses the decimal immediate 600 for the address). */
    struct CVec<ISerializable> mapCrafts; /* Serialized as m_mapCrafts (VProperty). */
    undefined field37_0x288[24]; /* Unclaimed 0x288..0x2A0; the ctor zeroes 0x288/0x290/0x298. */
    struct Node *mapmarks; /* Serialized as m_mapmarks through OProperty (dynamically serialized object pointer). Profile_Constructor allocates New(0x128) and calls Node::Node, then stores the result here, so the pointee is a Node - more specific than the repo's ISerializable. */
    int cash; /* Serialized as m_cash (IProperty). Ctor writes 0. */
    undefined field40_0x2ac[12]; /* Unclaimed 0x2AC..0x2B8; the ctor zeroes the qword at 0x2B0. */
    int npcIndex; /* Serialized as m_npc_index (IProperty). */
    undefined field42_0x2bc[4]; /* Unclaimed 0x2BC..0x2C0. */
    struct SentinelList<ISerializable> npcs; /* serialized as m_npcs through lProperty (vtable 0x140354b38). 16-byte sentinel-list header: Profile::Profile 0x140289530 zeroes it, allocates a 0x18-byte sentinel with operator new (0x1402896fb), links the sentinel to itself and stores it at 0x2C0 while the count at 0x2C8 stays 0 */
    struct SentinelList<ISerializable> items; /* serialized as m_items; same 16-byte sentinel-list header as npcs (operator new(0x18) at 0x14028971f stores the self-linked sentinel at 0x2D0, count at 0x2D8) */
    undefined field45_0x2e0[4]; /* Unclaimed 0x2E0..0x2E4; the ctor writes the byte 1 at 0x2E0 (hypothesis: a leading flag byte plus 3 bytes of padding). */
    int reinforcementState; /* Serialized as m_reinforcement_state (IProperty). Ctor writes 0. */
    byte endrace; /* Serialized as m_endrace (BProperty). */
    byte endwar; /* Serialized as m_endwar (BProperty). The ctor clears 0x2E8/0x2E9 with one 16-bit store. */
    byte endstrike; /* Serialized as m_endstrike (BProperty); the ctor writes this byte on its own. */
    undefined field50_0x2eb[1]; /* Unclaimed 0x2EB..0x2EC. */
    int escalation; /* Serialized as m_escalation (IProperty). */
    byte flagshipLost; /* Serialized as m_flagship_lost (BProperty). The ctor clears 0x2F0/0x2F1 with one 16-bit store. */
    byte burnFuel; /* Serialized as m_burn_fuel (BProperty). */
    undefined field54_0x2f2[2]; /* Unclaimed 0x2F2..0x2F4. */
    int rams; /* Serialized as m_rams (IProperty). The ctor clears 0x2F4..0x2FC with one qword store. */
    float alert; /* Serialized as m_alert (FProperty). */
    float alertHr; /* Serialized as m_alert_hr (FProperty). */
    undefined field58_0x300[4]; /* Unclaimed 0x300..0x304. */
    float radioDuration; /* Serialized as m_radio_duration (FProperty). Ctor writes FLT_MAX (0x7f7fffff). */
    float radioDurationBase; /* Serialized as m_radio_duration_base (FProperty). Ctor writes FLT_MAX as a qword, so 0x30C is cleared too. */
    undefined field61_0x30c[4]; /* Unclaimed 0x30C..0x310. */
    int enigmaSet[4]; /* Serialized per element as m_enigma_set1..m_enigma_set4 (IProperty at 0x310/0x314/0x318/0x31C). The ctor clears 0x310 and 0x318 with qword stores. */
    int enigmaKey[12]; /* Serialized per element as m_enigma_key1..m_enigma_key12 (IProperty at 0x320..0x34C). The ctor fills 0x330..0x34C from Localization_FindEntry lookups. */
    byte enigmaGot[12]; /* Serialized per element as m_enigma_got1..m_enigma_got12 (BProperty): 12 raw flag bytes at 0x350..0x35C. The ctor sets the first four to 1 (param_1[0x6a]=0x01010101) and clears 0x358..0x35C with a dword store. */
    int enigmaTimer; /* Serialized as m_enigma_timer (IProperty). Ctor writes -1. */
    float tadsRecord; /* Serialized as m_tads_record (FProperty). The ctor clears 0x360/0x364 with one qword store. */
    int intelData; /* Serialized as m_intel_data (IProperty). */
    byte ant; /* Serialized as m_ant (BProperty). Ctor writes 1. */
    undefined field69_0x369[3]; /* Unclaimed 0x369..0x36C. */
    int charFear; /* Serialized as m_char_fear (IProperty). */
    int charGerat; /* Serialized as m_char_gerat (IProperty). */
    int charRomani; /* Serialized as m_char_romani (IProperty). */
    int charFaith; /* Serialized as m_char_faith (IProperty). */
    int charRight; /* Serialized as m_char_right (IProperty). */
    int charForce; /* Serialized as m_char_force (IProperty). */
    int charWealth; /* Serialized as m_char_wealth (IProperty; the registration uses the decimal immediate 900 for the address). */
    int charKindness; /* Serialized as m_char_kindness (IProperty). */
    float charFearVal; /* Serialized as m_char_fear_val (FProperty). The eight *Val floats run 0x38C..0x3AC and the ctor clears them with qword stores. */
    float charGeratVal; /* Serialized as m_char_gerat_val (FProperty). */
    float charRomaniVal; /* Serialized as m_char_romani_val (FProperty). */
    float charFaithVal; /* Serialized as m_char_faith_val (FProperty). */
    float charRightVal; /* Serialized as m_char_right_val (FProperty). */
    float charForceVal; /* Serialized as m_char_force_val (FProperty). */
    float charWealthVal; /* Serialized as m_char_wealth_val (FProperty). */
    float charKindnessVal; /* Serialized as m_char_kindness_val (FProperty). */
    undefined field86_0x3ac[4]; /* Unclaimed 0x3AC..0x3B0. */
    longlong nextCreatureId; /* Serialized as nextCreatureId through I64Property, so the width is 64-bit. The ctor writes a qword 1 (param_1[0x76]=1). */
    int nextHistoryDesign; /* Serialized as nextHistoryDesign (IProperty). Ctor writes 1. */
    undefined field89_0x3bc[4]; /* Unclaimed 0x3BC..0x3C0. */
    struct CVec<ISerializable> lastPlayerPositionsKnown; /* Serialized as vecLastPlayerPositionsKnown (VProperty, object-pointer vector). The ctor zeroes 0x3C0/0x3C8/0x3D0. */
    undefined field91_0x3d8[24]; /* Unclaimed 0x3D8..0x3F0; the ctor writes qword 0 at 0x3D8, qword 1 at 0x3E0 and dword 0 at 0x3E8. */
    struct HashMap trigger; /* HashMap<EscadraName, 4-byte float value>: 64-byte header, 0x38-byte cells with key@0x10 and float value@0x30, load factor 1.0f. Built by 0x140288840 (LEA RCX,[RSI+0x3f0]; CALL at 0x140289747). Serialized as m_trigger through msfProperty vtable 0x140373688 ('name|float' records, cell+0x30 read as float); readers include Profile_CreateTutorialTrigger 0x140215110, Creature_HandleTutorialTrigger 0x1401bbeb0 and saveEventsToProfile_ 0x1402a37c0, which clears this map before repopulating it. */
    struct HashMap unlocks; /* HashMap<EscadraName, 4-byte float value>: same 64-byte header and 0x38-byte cells as trigger (ctor at 0x140289754). Serialized as m_unlocks through the same msfProperty codec. Profile_UnlockShip 0x1402a8ed0 reads an entry value as float (*(float *)(cell+0x30) == 0.0) and stores 1.0f, inserting through 0x1400a1170. */
    struct HashMap strigger; /* HashMap<EscadraName, EscadraName>: same 64-byte header, but 0x50-byte cells - key@0x10 and a full 0x20-byte string value@0x30. Inline ctor at 0x140289761: LEA ECX,[RBP+0x50]; CALL 0x140334094 (one New(0x50) sentinel stored at +0x8), zeroed bucket triple, mask 7, count 8, load factor 1.0f, then the 16-slot bucket vector at 0x1402897b6. Serialized as m_strigger through mssProperty vtable 0x1403736b0 ('name|text' records). The header type is shared with the other three members; only the cell type differs. */
    struct HashMap events; /* HashMap<EscadraName, 4-byte float value>: ctor at 0x1402897bc, same 0x38-byte cell instantiation as trigger/unlocks. Serialized as m_events through msfProperty. Profile_GetDiscontentEventName 0x1400ba0f0 looks the 'EVENT_DISCONTENT_01' entry up here and tests cell+0x30 against 0.0. */
    struct CVec<int> arguments; /* serialized as m_arguments through VIProperty (vtable 0x140354b88): 24-byte CVec<i32> triple at 0x4F0/0x4F8/0x500. viProperty_SerializeInts 0x140191430 counts (end - begin) >> 2 and reads ints at stride 4 */
    int demoState; /* Serialized as m_demo_state (IProperty). */
    undefined field98_0x50c[4]; /* Unclaimed 0x50C..0x510. */
    struct EscadraName demoLoot; /* Serialized as m_demo_loot (SProperty). Empty SSO string at ctor: 0 at 0x510/0x520, capacity 0xF at 0x528. */
    undefined field100_0x530[72]; /* Unclaimed 0x530..0x578, but the ctor initialises a container-shaped region here (0x1402897f7): zeroes +0..+0x10 and +0x30..+0x48, and allocates two New(0x48) sentinel nodes at +0x10/+0x20. No serializer key binds it. */
    float mapSkyOffsetX; /* Serialized as mapSkyOffset.x (FProperty). The ctor zeroes 0x578..0x580 with one qword store. */
    float mapSkyOffsetY; /* Serialized as mapSkyOffset.y (FProperty). */
    int mapSkySteps; /* Serialized as mapSkySteps (IProperty). The ctor zeroes 0x580..0x588 with one qword store. */
    uint mapSkySeed; /* Serialized as mapSkySeed through UiProperty (unsigned 32-bit); repo types it u32. */
    undefined field105_0x588[24]; /* Unclaimed 0x588..0x5A0; the ctor zeroes 0x588/0x590/0x598. */
    float gameVersion; /* Serialized as gameVersion (FProperty). Ctor writes 1.0f (0x3f800000). */
    undefined field107_0x5a4[28]; /* Unclaimed 0x5A4..0x5C0; the ctor zeroes 0x5A8/0x5B0/0x5B8. */
    undefined freeCaptains[24]; /* Serialized as vecFreeCaptains (codec PTR_Property_DestructorDerived1_140373730 walks inline 0x50-byte objects, not pointers). The ctor zeroes 0x5C0/0x5C8/0x5D0. Element layout not modelled, so only the 24-byte header is claimed. */
    int skirmishLevel; /* Serialized as skirmishLevel (IProperty). Ctor writes 1. */
    int nextSkirmishEscadraLevel; /* Serialized as nextSkirmishEscadraLevel (IProperty). The ctor writes a qword 1 at 0x5DC, so this is 1 and 0x5E0 is 0. */
    int totalCaptains; /* Serialized as totalCaptains (IProperty). */
    undefined field112_0x5e4[4]; /* Tail padding 0x5E4..0x5E8; the allocation is 0x5E8 (MOV ECX,0x5e8 in Profile_PreloadPurge 0x1402954a5). */
};

typedef struct ProfileVFTABLE ProfileVFTABLE, *PProfileVFTABLE;

struct ProfileVFTABLE { /* 140346068 */
    pointer field0_0x0;
    pointer field1_0x8;
    pointer Serialize;
    pointer Deserialize;
    pointer SerializeHeader;
    pointer field5_0x28;
    pointer field6_0x30;
    pointer field7_0x38;
};

typedef struct Profiler_Node Profiler_Node, *PProfiler_Node;

struct Profiler_Node { /* Highfleet 1.163 profiler tree node (.?AVProfiler_Node@@), 952 bytes (0x3B8). Size from the only allocation site, Profiler_CreateMainLoopNode 0x1402ab080: New(0x3b8) immediately followed by Profiler_Node_Constructor 0x1402ab180, which writes nothing above 0x3b0 (the last string field's capacity at 0x3b0 ends the 0x3b8 block). Parent is IObject, a vptr-only base: the constructor stores &IObjectVFTable first and Profiler_Node_ScalarDeletingDestructor 0x1402ab760 chains IObject_Destructor 0x1400...(same reason as Effect, the vptr-only base is not nested). The class is a frame-time sampler: 100-entry microsecond ring plus the QPC baseline, a child vector, a class-name string and an instance label. */
    undefined vfTable[8]; /* IObject's only member. Profiler_Node_Constructor 0x1402ab180 stores &IObjectVFTable first and then the real table 0x140374ad0 (saved as PTR_rep_1402877e0_..._140374ad0); that table's slot 0 is the scalar-deleting destructor 0x1402ab760. No Profiler_NodeVFTABLE composite exists, and the only base contribution is this pointer, so it stays raw. */
    struct EscadraName classname; /* Class name string, 'IObject' then 'Profiler_Node': Profiler_Node_Constructor 0x1402ab180 writes the 7-byte SSO literal IObject with length 7 / capacity 0xf at 0x08/0x18/0x20, then reallocates to the 'Profiler_Node' literal (memmove 0xd bytes). Same SSO triple as Mark's class-name field. */
    undefined field2_0x28[8]; /* Written as the qword 1 by Profiler_Node_Constructor 0x1402ab180 and never read by any of the three Profiler_Node functions (constructor, RecordFrameTime, destructor). hypothesis: an enabled/level flag. Left raw because a qword store cannot distinguish int from size_t. */
    struct CVec<undefined8> children; /* Child node array header (begin 0x30, end 0x38, capacity_end 0x40 - the destructor reads param_1[6]/[7]/[8] and frees the block). Profiler_Node_ScalarDeletingDestructor 0x1402ab760 walks begin..end and calls each element's deleting destructor, so the elements are 8-byte Profiler_Node pointers. The header is left raw because a CVec<Profiler_Node> composite cannot be created in the same transaction as Profiler_Node (the field type would not resolve yet). */
    int sampleIndex; /* Ring write cursor, 0..99: Profiler_RecordFrameTime 0x1402ab980 stores the new sample at this + 0x50 + sampleIndex*8 and wraps the index at 100. */
    undefined field5_0x4c[4]; /* Alignment padding before the sample ring. */
    ulonglong samples[100]; /* 100-sample ring of frame times in microseconds: Profiler_RecordFrameTime 0x1402ab980 writes this + 0x50 + index*8 and wraps at 100, which fixes the array end at 0x370. */
    ulonglong pendingSample; /* Initialised to -1 by Profiler_Node_Constructor 0x1402ab180 and set to -1 again after every recorded sample (Profiler_RecordFrameTime 0x1402ab980) - a 'no sample pending' marker sitting right before the QPC baseline. */
    ulonglong clockStart; /* QPC baseline: Profiler_InitClock 0x1402abed0 writes QueryPerformanceCounter here, and Profiler_RecordFrameTime 0x1402ab980 computes (now - clockStart) * 1000000 / clockFrequency. */
    ulonglong clockFrequency; /* QPC frequency: Profiler_InitClock 0x1402abed0 writes QueryPerformanceFrequency here; the divisor of the microsecond conversion in Profiler_RecordFrameTime 0x1402ab980. */
    ulonglong lastFrameMicros; /* Last converted frame time in microseconds, stored by Profiler_RecordFrameTime 0x1402ab980 next to the ring write. */
    byte field11_0x390; /* Byte set from Profiler_Node_Constructor 0x1402ab180's third argument (1 for the 'MAIN LOOP' node). No reader found, so it stays unnamed; hypothesis: an enabled/singleton flag. */
    undefined field12_0x391[7]; /* Padding between that flag and the label string. */
    struct EscadraName name; /* Instance label string: Profiler_Node_Constructor 0x1402ab180 CopyStrings the second argument ('MAIN LOOP', 'PROFILER') here with SSO triple 0x398/0x3a8/0x3b0; Profiler_Node_ScalarDeletingDestructor 0x1402ab760 frees it. */
};

typedef struct bProperty bProperty, *PbProperty;

struct bProperty { /* Highfleet 1.163 bProperty: bool text property. 64 bytes (0x40) = Property (0x28) + int code (0x28) + pad + byte * value (0x30) + byte defaultValue (0x38) + 7 pad. Size proof: New(0x40) with &BPropertyVFTABLE 0x140354a98 (initializeGuiProperties 0x14015fa60 builds m_clickable/m_checkable/m_textable/m_dropable and more, serializeProfile? 0x140297a60 many flags); COL 0x140379c78 resolves to .?AVbProperty@@. RTTI: single base Property (CHD 0x140379ca0). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 0 for this class, e.g. BPropertyVFTABLE 0x140354a98 (New(0x40)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable immediately after binding the name and value pointer; no constructor writes the upper 4 bytes. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    byte *value; /* bound storage pointer to a one-byte flag of the owner (initializeGuiProperties 0x14015fa60 binds owner+0xca0 = m_clickable and the neighbouring flag bytes). bProperty_ParseBoolText 0x14018fed0 sets **(byte **)(this+0x30) from the text 'true'/'false' */
    byte defaultValue; /* start-of-session copy of the bound flag byte, written by the ctor as a single byte through p[1].propertyName.string.array[8]; bProperty_WriteField 0x1401909e0 compares it with the bound byte and skips the line when equal. The single-byte width is why this class exceeds the 1-byte default by 7 filler bytes */
    undefined field5_0x39[7]; /* filler, not a member: 7 trailing bytes of the 0x40-byte allocation that no ctor, read or write slot touches */
};

typedef struct dProperty dProperty, *PdProperty;

struct dProperty { /* Highfleet 1.163 dProperty: double text property. 64 bytes (0x40) = Property (0x28) + int code (0x28) + pad + double * value (0x30) + double defaultValue (0x38). Note that dProperty shares code 1 with fProperty, so the code is a storage-family tag rather than a unique class id. Size proof: New(0x40) with &DPropertyVFTABLE 0x140354ac0 (initializeGuiProperties 0x14015fa60 builds m_gui_timestamp this way, showShipData? 0x1400744b0 builds several); COL 0x140379cf8 resolves to .?AVdProperty@@. RTTI: single base Property (CHD 0x140379d20). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 1 for this class, e.g. DPropertyVFTABLE 0x140354ac0 (New(0x40)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable immediately after binding the name and value pointer; no constructor writes the upper 4 bytes. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    double *value; /* bound storage pointer to the owner's double (showShipData? 0x1400744b0 binds the timestamp/clock doubles, and one site binds the global GameClock). dProperty_ReadField 0x14018ff10 stores atof through **(double **)(this+0x30) */
    double defaultValue; /* start-of-session copy of the bound double, written by the ctor as 8 bytes; dProperty_WriteField 0x140190a70 compares it with the bound double and skips the line when they are equal */
};

typedef struct fProperty fProperty, *PfProperty;

struct fProperty { /* Highfleet 1.163 fProperty: float text property. 64 bytes (0x40) = Property (0x28) + int code (0x28) + pad + float * value (0x30) + float defaultValue (0x38) + pad. Size proof: New(0x40) with &FPropertyVFTABLE 0x140352540 (initializeGuiProperties 0x14015fa60, Property_RegisterMarkFields 0x140077840); COL 0x140379700 resolves to .?AVfProperty@@, and the deleting destructor FProperty_ScalarDeletingDestructor 0x1400072b0 installs the same table before running Property_Destructor. RTTI: single base Property (CHD 0x140379728). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 1 for this class, e.g. FPropertyVFTABLE 0x140352540 (New(0x40)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable immediately after binding the name and value pointer; no constructor writes the upper 4 bytes. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    float *value; /* bound storage pointer to the owner's float (initializeGuiProperties 0x14015fa60 binds m_fontscale; Property_RegisterMarkFields 0x140077840 binds the mark float fields). fProperty_ReadField 0x14018ff40 stores (float)atof through **(float **)(this+0x30) */
    float defaultValue; /* start-of-session copy of the bound float, written by the ctor as 4 bytes; fProperty_WriteField 0x140190ae0 compares this float with the bound one and skips the line when they are equal */
    undefined field5_0x3c[4]; /* filler, not a member: 4 trailing bytes of the 0x40-byte allocation that no ctor, read or write slot touches */
};

typedef struct i64Property i64Property, *Pi64Property;

struct i64Property { /* Highfleet 1.163 i64Property: 64-bit integer text property. 64 bytes (0x40) = Property (0x28) + int code (0x28) + pad + longlong * value (0x30) + longlong defaultValue (0x38). Size proof: construction sites allocate New(0x40) with &I64PropertyVFTABLE 0x140354a70 (addAirshipProps? 0x1400feb90, MapShipEscadra_AddProperty 0x140103830, serializeProfile? 0x140297a60); COL 0x140379bf8 resolves to .?AVi64Property@@. RTTI: single base Property (CHD 0x140379c20). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 0 for this class, e.g. I64PropertyVFTABLE 0x140354a70 (New(0x40)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable immediately after binding the name and value pointer; no constructor writes the upper 4 bytes. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    longlong *value; /* bound storage pointer to the owner's 8-byte integer (addAirshipProps? 0x1400feb90 stores &owner->field; initializeGuiProperties 0x14015fa60 binds the m_gui_l1..l3 slots). i64Property_ReadField 0x14018ff80 writes **(longlong **)(this+0x30) from _atoi64; Serialize_WriteInt64Field 0x140190b50 prints it */
    longlong defaultValue; /* start-of-session copy of the bound 8-byte integer, written by the ctor; Serialize_WriteInt64Field 0x140190b50 compares the longlong at +0x38 with the bound one and returns without writing when they are equal */
};

typedef struct iProperty iProperty, *PiProperty;

struct iProperty { /* Highfleet 1.163 iProperty: int-valued text property. 64 bytes (0x40) = Property (0x28) + int code (0x28) + pad + int * value (0x30) + int defaultValue (0x38) + pad. Size proof: construction sites allocate New(0x40) and then store &IPropertyVFTABLE 0x140352518 (initializeGuiProperties 0x14015fa60, serializeProfile? 0x140297a60, Property_RegisterMarkFields 0x140077840); that table's complete-object-locator 0x140379630 resolves to RTTI .?AViProperty@@. RTTI: single base Property (CHD 0x140379658, numBaseClasses=2). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 0 for this class, e.g. IPropertyVFTABLE 0x140352518 (New(0x40)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable immediately after binding the name and value pointer; no constructor writes the upper 4 bytes. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    int *value; /* bound storage pointer, not an owned value: points at the owner's 4-byte int field (initializeGuiProperties 0x14015fa60 stores &owner->m_gui_i1; FX_AddProperty 0x140124e20 stores &owner->field). iProperty_ReadField 0x14018ffb0 writes **(int **)(this+0x30) from atoi, Serialize_WriteInt32Field 0x140190bb0 prints it */
    int defaultValue; /* start-of-session copy of the bound int, written by the ctor so WriteField can skip unchanged fields: Serialize_WriteInt32Field 0x140190bb0 compares the int at +0x38 against the bound int and writes nothing when they are equal */
    undefined field5_0x3c[4]; /* filler, not a member: 4 trailing bytes of the 0x40-byte allocation that no ctor, read or write slot touches */
};

typedef struct liProperty liProperty, *PliProperty;

struct liProperty { /* Highfleet 1.163 liProperty: list<int> text property. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + value pointer (0x30). Size proof: New(0x38) with vtable 0x140352568, COL 0x140379780 -> .?AVliProperty@@. RTTI: single base Property (CHD 0x1403797a8). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 7 for this class, e.g. vtable 0x140352568 (unlabelled, printed as PTR_LAB_140352568) ctor sites in someSortOfAirplaneAddProps 0x14000e090 (listBombs, listNurses, listAAMissiles; New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    undefined *value; /* bound storage pointer to the owner's list header {head, count}, count at +0x8, of 4-byte ints. liProperty_WriteField 0x140190c40 walks the ring and prints the int at node+0x10 per element; liProperty_ReadField 0x140190000 appends one int per parsed line; the clear slot 0x140191d80 unlinks and frees the nodes and decrements the count. Note that lProperty is the same size and shape but binds a different vtable and code - the two are layout-identical, not the same class. No datatype models this ring, so the pointer stays untyped. */
};

typedef struct listVectorsProperty listVectorsProperty, *PlistVectorsProperty;

struct listVectorsProperty { /* Highfleet 1.163 listVectorsProperty: list of float pairs. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + value pointer (0x30). Size proof: New(0x38) with vtable 0x14035df50, COL 0x14037d6b8 -> .?AVlistVectorsProperty@@. RTTI: single base Property (CHD 0x14037d6e0). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 12 for this class, e.g. vtable 0x14035df50 (unlabelled, printed as PTR_ListVectorsProperty_ScalarDeletingDestructor_14035df50) ctor sites in addAirshipProps? 0x1400feb90 (m_listSubtargets; New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    undefined *value; /* bound storage pointer to an intrusive list header {head, count} (count at +0x8) whose nodes are 0x18 bytes = {next, prev, float x, float y}. listVectorsProperty_ReadField 0x140190090 sscanf's '%f %f' into a New(0x18) node and links it into the ring; listVectorsProperty_SerializePairs 0x140190cf0 walks the ring and prints x (node+0x10) and y (node+0x14) per line; the clear slot is ListProperty_ResetValues 0x140191ef0. No datatype models this ring, so the pointer stays untyped. */
};

typedef struct lProperty lProperty, *PlProperty;

struct lProperty { /* Highfleet 1.163 lProperty: list-of-objects property by name only. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + value pointer (0x30). Size proof: New(0x38) with vtable 0x140354b38, COL 0x140379e78 -> .?AVlProperty@@. RTTI: single base Property (CHD 0x140379ea0). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 4 for this class, e.g. vtable 0x140354b38 (unlabelled, printed as PTR_LAB_140354b38) ctor sites in addAirshipProps? 0x1400feb90 (m_listMapShips) and serializeProfile? 0x140297a60 (New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    undefined *value; /* bound storage pointer to the owner's list of owned objects: the header is {head, count} with the count at +0x8 (addAirshipProps? 0x1400feb90 binds &owner->m_listMapShips). lProperty_Clear 0x140191d00 walks the ring, runs the deleting destructor of elements whose status byte (+0x28) has low bits 7, unlinks and frees each node and decrements the count; lProperty_WriteField 0x140190c10 writes nothing when the header pointer is null, otherwise hands the property name to Node::WriteParameter_ without printing the value. No datatype models this ring, so the pointer stays untyped. */
};

typedef struct miiProperty miiProperty, *PmiiProperty;

struct miiProperty { /* Highfleet 1.163 miiProperty: map<int,int> text property. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + value pointer (0x30). Size proof: New(0x38) with vtable 0x140369248, COL 0x14037f928 -> .?AVmiiProperty@@. RTTI: single base Property (CHD 0x14037f950). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 9 for this class, e.g. vtable 0x140369248 (unlabelled, printed as PTR_Property_ScalarDeletingDestructorAlt_140369248) ctor sites in InitializeAppProperties 0x14023d450 (New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    undefined *value; /* bound storage pointer to a std::map<int,int> (red-black tree: miiProperty_SerializePairs 0x140190db0 walks it in order, testing the node colour byte at +0x19 and printing the int at +0x1c then the int at node+0x20 per line; the map header at value+0 points at the tree root). Slot +2 (0x140190150) frees the map storage. No std::map datatype exists in this database, so the pointer stays untyped. Sharing code 9 with msfProperty shows the code is a storage-family tag, not a class id. */
};

typedef struct msfProperty msfProperty, *PmsfProperty;

struct msfProperty { /* Highfleet 1.163 msfProperty: map<string,float> text property. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + value pointer (0x30). Size proof: New(0x38) with vtable 0x140373688, COL 0x140380678 -> .?AVmsfProperty@@. RTTI: single base Property (CHD 0x1403806a0). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 9 for this class, e.g. vtable 0x140373688 (unlabelled, printed as PTR_Property_DestructorDerived2_140373688) ctor sites in serializeProfile? 0x140297a60 and Profile_LoadSaveFile 0x140295500 (New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    struct HashMap *value; /* bound storage: the 64-byte HashMap header behind Profile.trigger (0x3F0), Profile.unlocks (0x430) and Profile.events (0x4B0). WriteField 0x140190ea0 walks it through head@0x08 and prints cell+0x30 as float; ReadField 0x140190170 hands it to HashMap_InsertStringKey 0x14018e9c0 at 0x140190221. */
};

typedef struct mssProperty mssProperty, *PmssProperty;

struct mssProperty { /* Highfleet 1.163 mssProperty: map<string,string> text property. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + value pointer (0x30). Size proof: New(0x38) with vtable 0x1403736b0, COL 0x1403806f8 -> .?AVmssProperty@@. RTTI: single base Property (CHD 0x140380720). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 10 for this class, e.g. vtable 0x1403736b0 (unlabelled, printed as PTR_LAB_1403736b0) ctor sites in serializeProfile? 0x140297a60 (New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    struct HashMap *value; /* bound storage: the 64-byte HashMap header of Profile.strigger (0x470), whose cells are 0x50 bytes with an inline EscadraName value. WriteField 0x140190fa0 walks it through head@0x08 and writes the key/value pair at cell+0x30; ReadField 0x140190340 inserts through HashMap_InsertStringPairKey 0x14018efa0 at 0x14019044b. */
};

typedef struct oProperty oProperty, *PoProperty;

struct oProperty { /* Highfleet 1.163 oProperty: object-reference property. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + value pointer (0x30). No default copy: the class is 0x38 where the scalars are 0x40. Size proof: New(0x38) with &OPropertyVFTABLE 0x140354b10, COL 0x140379df8 -> .?AVoProperty@@. RTTI: single base Property (CHD 0x140379e20). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 3 for this class, e.g. OPropertyVFTABLE 0x140354b10 ctor sites in InitializeLevelProperties 0x1402d9c70 (m_world, m_world_trade) and serializeProfile? 0x140297a60 (New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    struct ISerializable **value; /* bound storage pointer to the owner's object-reference slot, so the pointee is itself an ISerializable pointer (InitializeLevelProperties 0x1402d9c70 binds &GlobalNode_ / &GlobalNodeElectricBoogaloo; addAirshipProps? 0x1400feb90 binds &owner->m_inventory). oProperty_ReadField 0x140190530 resolves the text id with DynNewSerializable, runs the new object's vtable +0x18 (Deserialize) and stores the pointer through **this+0x30; oProperty_WriteField 0x1401910b0 reads the same slot, prints the referenced object's +0x28 value and delegates to its vtable +0x10 (Serialize). Clear slot is 0x140061e40. */
};

typedef struct sProperty sProperty, *PsProperty;

struct sProperty { /* Highfleet 1.163 sProperty: string text property. 88 bytes (0x58) = Property (0x28) + int code (0x28) + pad + EscadraName * value (0x30) + inline EscadraName defaultValue (0x38..0x58). Size proof: every site allocates New(0x58) with &SPropertyVFTABLE 0x140354ae8 (initializeGuiProperties 0x14015fa60 alone builds seven of them; InitializeLevelProperties 0x1402d9c70 builds LVL_SCRIPT and LVL_BACKGROUND); COL 0x140379d78 resolves to .?AVsProperty@@. The inline default is why this class is 0x58 where its scalar siblings are 0x40. RTTI: single base Property (CHD 0x140379da0). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 2 for this class, e.g. SPropertyVFTABLE 0x140354ae8 (New(0x58)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable immediately after binding the name and value pointer; no constructor writes the upper 4 bytes. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    struct EscadraName *value; /* bound storage pointer to the owner's EscadraName (initializeGuiProperties 0x14015fa60 binds owner+0xa98/0xa40/0xa60/0xc10...; InitializeLevelProperties 0x1402d9c70 binds the global LVL_SCRIPT and LVL_BACKGROUND strings). sProperty_ReadField 0x1401905a0 copies the parsed text into it with stringCopyWithMemoryFree */
    struct EscadraName defaultValue; /* inline start-of-session copy of the bound string: the ctor zeroes length (+0x48) and sets capacity 0xf (+0x50), then copies the live value in. sProperty_SerializeString 0x140191130 compares length at +0x48 and memcmp against this copy and skips the line when the value is unchanged */
};

typedef struct ui64Property ui64Property, *Pui64Property;

struct ui64Property { /* Highfleet 1.163 ui64Property: unsigned 64-bit text property. 64 bytes (0x40) = Property (0x28) + int code (0x28) + pad + ulonglong * value (0x30) + ulonglong defaultValue (0x38). Size proof: New(0x40) with &ui64PropertyVFTABLE 0x1403689e0 (serializeProfile? 0x140297a60 builds the m_id property this way); COL 0x14037f300 resolves to .?AVui64Property@@. RTTI: single base Property (CHD 0x14037f328). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 0 for this class, e.g. ui64PropertyVFTABLE 0x1403689e0 (New(0x40)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable immediately after binding the name and value pointer; no constructor writes the upper 4 bytes. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    ulonglong *value; /* bound storage pointer to an 8-byte unsigned field of the owner - serializeProfile? 0x140297a60 binds it to &object->m_id, so this is the property an object id is serialized through. Serialize_WriteUInt64Field 0x1401911e0 reads **(__uint64 **)(this+0x30); the read slot reuses i64Property_ReadField 0x14018ff80 */
    ulonglong defaultValue; /* start-of-session copy of the bound 8-byte unsigned value, written by the ctor; Serialize_WriteUInt64Field 0x1401911e0 compares it with the bound value and skips the line when they are equal */
};

typedef struct uiProperty uiProperty, *PuiProperty;

struct uiProperty { /* Highfleet 1.163 uiProperty: unsigned-int text property. 64 bytes (0x40) = Property (0x28) + int code (0x28) + pad + uint * value (0x30) + uint defaultValue (0x38) + pad. Size proof: New(0x40) with &UiPropertyVFTABLE 0x140360eb0 (InitializeAppProperties 0x14023d450, initializeGuiProperties 0x14015fa60, InitializeLevelProperties 0x1402d9c70); COL 0x14037e1e0 resolves to .?AVuiProperty@@. RTTI: single base Property (CHD 0x14037e208). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 0 for this class, e.g. UiPropertyVFTABLE 0x140360eb0 (New(0x40)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable immediately after binding the name and value pointer; no constructor writes the upper 4 bytes. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    uint *value; /* bound storage pointer to the owner's unsigned int (initializeGuiProperties 0x14015fa60 binds the m_alarm_color slot; InitializeLevelProperties 0x1402d9c70 binds LVL_BACKGROUND_COLOR). uiProperty_ReadField 0x140190630 stores atoll's low 32 bits through **(uint **)(this+0x30) */
    uint defaultValue; /* start-of-session copy of the bound uint, written by the ctor; uiProperty_WriteField 0x140191240 compares it with the bound uint and skips the line when they are equal */
    undefined field5_0x3c[4]; /* filler, not a member: 4 trailing bytes of the 0x40-byte allocation that no ctor, read or write slot touches */
};

typedef struct vectorVectorsProperty vectorVectorsProperty, *PvectorVectorsProperty;

struct vectorVectorsProperty { /* Highfleet 1.163 vectorVectorsProperty: vector of float pairs. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + value pointer (0x30). Size proof: New(0x38) with vtable 0x14035df78, COL 0x14037d738 -> .?AVvectorVectorsProperty@@. RTTI: single base Property (CHD 0x14037d760). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 13 for this class, e.g. vtable 0x14035df78 (unlabelled, printed as PTR_VectorVectorsProperty_ScalarDeletingDestructor_14035df78) ctor sites in handleAircraftPropsCombat 0x140103230 (vecTargetPositions) and addShipProperties? 0x140100f10 (New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    undefined *value; /* bound storage pointer to a native three-pointer vector header (24 bytes: begin/end/capacity_end) with 8-byte elements, each a pair of floats: vectorVectorsProperty_ReadField 0x140190710 sscanf's '%f %f' and stores the two floats as one 8-byte element at *(value+8), advancing end by 8 and growing through VectorStride8_InsertValue; the clear slot is ListProperty_ResetValues 0x140191ef0. A CVec<Vec2> datatype would let this be typed; it does not exist yet, so the pointer stays untyped. */
};

typedef struct viProperty viProperty, *PviProperty;

struct viProperty { /* Highfleet 1.163 viProperty: vector<int> text property. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + CVec<int> * value (0x30). Size proof: New(0x38) with &VIPropertyVFTABLE 0x140354b88, COL 0x140379f78 -> .?AVviProperty@@; deleting destructor VIProperty_Destructor 0x1400603a0 reinstalls the same table. RTTI: single base Property (CHD 0x140379fa0). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 8 for this class, e.g. VIPropertyVFTABLE 0x140354b88 ctor sites in InitializeLevelProperties 0x1402d9c70 (LVL_BUILDINGS_CODES -> &buildingCodes) and showShipData? 0x1400744b0 (New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    struct CVec<int> *value; /* bound storage pointer to a native three-pointer vector header of int (24 bytes: begin/end/capacity_end, stride 4). viProperty_ReadField 0x140190790 pushes atoi's result at *(value+8) and advances it by 4, growing through VectorStride4_InsertValue when end == capacity_end; viProperty_SerializeInts 0x140191430 derives the count as (end - begin) >> 2 and prints each int; the clear slot is ListProperty_ResetValues 0x140191ef0, which only resets end = begin. */
};

typedef struct VProperty VProperty, *PVProperty;

struct VProperty { /* 140331d78 */
    struct Property base; /* Inherited Property prefix (40 B: vfTable + propertyName EscadraName). Renamed from 'Base' to the pass-2 convention. Property::Property 0x14018f6f0 runs first and the derived table is installed afterwards: ObjectsLibrary::ObjectsLibrary 0x140281500 does New(0x38), Property::Property, then p->vfTable = &VPropertyVFTABLE 0x14035df28. */
    int code; /* observed 5 for vProperty at all five construction sites (fxAddProperty 0x140124e20, StatList_RegisterProperties 0x140282140, ObjectsLibrary 0x140281500, addAirshipProps? 0x1400feb90, initializeGuiProperties 0x14015fa60); replaces the earlier undefined8 filler, whose upper 4 bytes are never written. 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined4 field2_0x2c;
    struct CVec<ISerializable> *value; /* bound storage pointer to a native three-pointer vector header (24 bytes: begin/end/capacity_end, 8-byte elements) of child ISerializable objects - fxAddProperty 0x140124e20 binds &owner->m_checklist, ObjectsLibrary 0x140281500 and StatList_RegisterProperties 0x140282140 bind globals. VProperty::Clear 0x140191e90 deletes children whose status byte (+0x28) has low bits 7 and pops by shrinking end; slot +1 0x1401912a0 writes each child's +0x28 code then calls its Serialize; slot +2 DeserializeDynamic 0x140190660 creates children with DynNewSerializable and appends through vec_realloc_insert. */
};

typedef struct vsProperty vsProperty, *PvsProperty;

struct vsProperty { /* Highfleet 1.163 vsProperty: vector<EscadraName> text property. 56 bytes (0x38) = Property (0x28) + int code (0x28) + pad + CVec<EscadraName> * value (0x30). Size proof: New(0x38) with vtable 0x140373660, COL 0x1403805f8 -> .?AVvsProperty@@. RTTI: single base Property (CHD 0x140380620). */
    struct Property base; /* inherited Property subobject (vptr + propertyName). RTTI-proven single base: this class's ClassHierarchyDescriptor lists numBaseClasses=2 - base0 = the class itself, base1 = Property (BCD 0x1403796b0, the parent shared by all 19 XProperty classes). No XProperty derives from VProperty: the family is flat, one level below Property. */
    int code; /* observed 11 for this class, e.g. vtable 0x140373660 (unlabelled, printed as PTR_LAB_140373660) ctor sites in serializeProfile? 0x140297a60 (New(0x38)). 4-byte constant every ctor of this class stores through *(undefined4 *)&p[1].vfTable right after binding the name and value pointer; the upper 4 bytes are never written. Values group the family by storage kind (0 integer, 1 float, 2 string, 3 object, 4-15 container kinds; per-class table in PropertyFamily.notes.md). No reader of this code was found anywhere in the property family, so its consumer is unproven (hypothesis: an editor/serializer dispatch keyed by storage kind). Kept as int. */
    undefined field2_0x2c[4]; /* filler, not a member: the constructor writes only 4 bytes at +0x28 (`*(undefined4 *)&p[1].vfTable = <code>`), so the upper half of the 8-byte slot is never written */
    struct CVec<EscadraName> *value; /* bound storage pointer to a native three-pointer vector header of EscadraName (24 bytes: begin/end/capacity_end, element stride 0x20). vsProperty_ReadField 0x1401907e0 copy-constructs the parsed string into *(value+8) and advances the end pointer by 0x20, growing through 0x140056080 when end == capacity_end; the clear slot 0x140191f10 frees the element buffer and resets end = begin. That clear slot is symbolized HashMap_Clear, but its body is a vector reset, so vsProperty is a vector<string>, not a map - the symbol name is wrong. */
};

typedef struct BlendDesc BlendDesc, *PBlendDesc;

struct BlendDesc { /* 0x34-byte render-state descriptor used as a value cache key by the shader initialisers. Layout is thirteen 4-byte fields: Render_BlendDescDefault 0x140086750 writes all thirteen (4-byte stores at +0/+4/+8/+0xc/+0x14/+0x18 mixed with zeroing qword stores that cover the rest) and List_FindOrAppendNode80 0x140083d70 compares and copies exactly 0x34 bytes (memcmp(node+0x10, key, 0x34); the new node copies six qwords plus the dword at +0x30). Field types are NOT claimed: 0x34 is also exactly sizeof(D3D11_SAMPLER_DESC) while a D3D11_BLEND_DESC is 0x108, and no function that interprets an individual field was found, so every entry is a raw dword with its default recorded. Defaults: +0x00=0x15, +0x04=1, +0x08=1, +0x0c=1, +0x10=0, +0x14=0, +0x18=1, +0x1c..+0x30=0. */
    undefined4 field0x00; /* Render_BlendDescDefault writes 0x15; type and meaning unproven */
    undefined4 field0x04; /* Render_BlendDescDefault writes 1 */
    undefined4 field0x08; /* Render_BlendDescDefault writes 1 */
    undefined4 field0x0c; /* Render_BlendDescDefault writes 1 (low half of a qword store of 1) */
    undefined4 field0x10; /* Render_BlendDescDefault writes 0 (high half of the qword store at +0xc) */
    undefined4 field0x14; /* Render_BlendDescDefault writes 0 */
    undefined4 field0x18; /* Render_BlendDescDefault writes 1 */
    undefined4 field0x1c; /* zeroed by the qword store at +0x1c */
    undefined4 field0x20; /* zeroed by the qword store at +0x1c */
    undefined4 field0x24; /* zeroed by the qword store at +0x24 */
    undefined4 field0x28; /* zeroed by the qword store at +0x24 */
    undefined4 field0x2c; /* zeroed by the qword store at +0x2c */
    undefined4 field0x30; /* zeroed by the qword store at +0x2c; the key copy in List_FindOrAppendNode80 ends with this dword (0x34 bytes total) */
};

typedef struct ConstantBuffer<UCBConstants2@ShaderGlitch> ConstantBuffer<UCBConstants2@ShaderGlitch>, *PConstantBuffer<UCBConstants2@ShaderGlitch>;

typedef struct ShaderData ShaderData, *PShaderData;

typedef struct UCBConstants2@ShaderGlitch UCBConstants2@ShaderGlitch, *PUCBConstants2@ShaderGlitch;

struct UCBConstants2@ShaderGlitch {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param1; /* Bound at cb+0x24 by Effect_AddFloatParamBound(effect, cb+0x24) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param2; /* Bound at cb+0x28 by Effect_AddFloatParamBound(effect, cb+0x28) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param3; /* Bound at cb+0x2c by Effect_AddFloatParamBound(effect, cb+0x2c) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param4; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param5; /* Bound at cb+0x34 by Effect_AddFloatParamBound(effect, cb+0x34) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
};

struct ShaderData {
    void *vfTable; /* Installed by the class constructor: 0x140359108 in ShaderData_Constructor 0x14009f930. Slot 0 is the DB's Thunk_PureCall (the database labels this table PTR_Thunk_PureCall_140359108), i.e. the class has no destructor of its own and every concrete subclass installs its own table. No <Class>VFTABLE composite exists for this family yet, and the toolkit cannot create function definitions for the slots, so the member stays void *. */
    void *device; /* Device wrapper, ShaderData::ShaderData's 2nd argument; every Effect_Add* wrapper passes Effect.context here. */
    void *owner; /* Owning Effect, 3rd constructor argument: the buffer notifies it when its contents change (the DB's ShaderData_ResetVTable 0x14009fb40 is the notification hook). */
    int slot; /* Shader bind slot (the b-register index), 4th constructor argument; every call site in the shader constructors passes a small literal (0, 1, 2, 3). */
    int stage; /* hypothesis: shader stage of the block - 1 for the three blocks only the vertex programs read (UCBConstantsVertex@ShaderDeferringCloseAndPrebloom, UCBConstantsVertex@ShaderDeferringFarPrerendered, UCBConstants2@ShaderRainDrops), 2 for the other 34. The 5th ShaderData_Constructor argument; the previous name "blockSize" is refuted because ShaderLighting passes 2 while its block is 0x1e0 (MOV dword ptr [RSP+0x20],0x2 at 0x140094e53 feeding the call at 0x140094e68). */
};

struct ConstantBuffer<UCBConstants2@ShaderGlitch> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderGlitch and bind slot 2; the concrete table 0x140357ec0 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants2@ShaderGlitch@@@@, type descriptor 0x1403c4400. */
    struct UCBConstants2@ShaderGlitch block; /* The uploaded block: 0x18 bytes = 0x40 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x20, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x18 -> 0x20). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x20 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants2@ShaderOutline> ConstantBuffer<UCBConstants2@ShaderOutline>, *PConstantBuffer<UCBConstants2@ShaderOutline>;

typedef struct UCBConstants2@ShaderOutline UCBConstants2@ShaderOutline, *PUCBConstants2@ShaderOutline;

struct UCBConstants2@ShaderOutline {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderOutline_Init 0x140096760: a ShaderParamVectorNew over 4 floats. */
    float param1; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderOutline_Init 0x140096760: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x14[4]; /* Tail of the block: no ShaderParam*New in ShaderOutline_Init 0x140096760 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 24 bytes while the bound parameters end at 0x14. */
};

struct ConstantBuffer<UCBConstants2@ShaderOutline> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderOutline and bind slot 1; the concrete table 0x140358328 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants2@ShaderOutline@@@@, type descriptor 0x1403c4680. */
    struct UCBConstants2@ShaderOutline block; /* The uploaded block: 0x18 bytes = 0x40 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x20, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x18 -> 0x20). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x20 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants2@ShaderPrebloomAndOutline> ConstantBuffer<UCBConstants2@ShaderPrebloomAndOutline>, *PConstantBuffer<UCBConstants2@ShaderPrebloomAndOutline>;

typedef struct UCBConstants2@ShaderPrebloomAndOutline UCBConstants2@ShaderPrebloomAndOutline, *PUCBConstants2@ShaderPrebloomAndOutline;

struct UCBConstants2@ShaderPrebloomAndOutline {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderPrebloomAndOutline_Init 0x140097f40: a ShaderParamVectorNew over 4 floats. */
    float param1[4]; /* Bound at cb+0x30 by Effect_AddVectorParamBound(effect, cb+0x30) in ShaderPrebloomAndOutline_Init 0x140097f40: a ShaderParamVectorNew over 4 floats. */
    float param2; /* Bound at cb+0x40 by Effect_AddFloatParamBound(effect, cb+0x40) in ShaderPrebloomAndOutline_Init 0x140097f40: a ShaderParamFloatNew writes a single float here. */
    float param3; /* Bound at cb+0x44 by Effect_AddFloatParamBound(effect, cb+0x44) in ShaderPrebloomAndOutline_Init 0x140097f40: a ShaderParamFloatNew writes a single float here. */
};

struct ConstantBuffer<UCBConstants2@ShaderPrebloomAndOutline> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderPrebloomAndOutline and bind slot 1; the concrete table 0x1403586c8 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants2@ShaderPrebloomAndOutline@@@@, type descriptor 0x1403c4830. */
    struct UCBConstants2@ShaderPrebloomAndOutline block; /* The uploaded block: 0x28 bytes = 0x50 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x30, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x28 -> 0x30). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x30 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants2@ShaderPrebloomAndOutlineLOD> ConstantBuffer<UCBConstants2@ShaderPrebloomAndOutlineLOD>, *PConstantBuffer<UCBConstants2@ShaderPrebloomAndOutlineLOD>;

typedef struct UCBConstants2@ShaderPrebloomAndOutlineLOD UCBConstants2@ShaderPrebloomAndOutlineLOD, *PUCBConstants2@ShaderPrebloomAndOutlineLOD;

struct UCBConstants2@ShaderPrebloomAndOutlineLOD {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0: a ShaderParamVectorNew over 4 floats. */
    float param1[4]; /* Bound at cb+0x30 by Effect_AddVectorParamBound(effect, cb+0x30) in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0: a ShaderParamVectorNew over 4 floats. */
    float param2; /* Bound at cb+0x40 by Effect_AddFloatParamBound(effect, cb+0x40) in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0: a ShaderParamFloatNew writes a single float here. */
    float param3; /* Bound at cb+0x44 by Effect_AddFloatParamBound(effect, cb+0x44) in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0: a ShaderParamFloatNew writes a single float here. */
};

struct ConstantBuffer<UCBConstants2@ShaderPrebloomAndOutlineLOD> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderPrebloomAndOutlineLOD and bind slot 1; the concrete table 0x140358820 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants2@ShaderPrebloomAndOutlineLOD@@@@, type descriptor 0x1403c4970. */
    struct UCBConstants2@ShaderPrebloomAndOutlineLOD block; /* The uploaded block: 0x28 bytes = 0x50 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x30, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x28 -> 0x30). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x30 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants2@ShaderRainDrops> ConstantBuffer<UCBConstants2@ShaderRainDrops>, *PConstantBuffer<UCBConstants2@ShaderRainDrops>;

typedef struct UCBConstants2@ShaderRainDrops UCBConstants2@ShaderRainDrops, *PUCBConstants2@ShaderRainDrops;

struct UCBConstants2@ShaderRainDrops {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderRainDrops_Init 0x14009a3a0: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x4[4]; /* Tail of the block: no ShaderParam*New in ShaderRainDrops_Init 0x14009a3a0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 8 bytes while the bound parameters end at 0x4. */
};

struct ConstantBuffer<UCBConstants2@ShaderRainDrops> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderRainDrops and bind slot 1; the concrete table 0x140358a28 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants2@ShaderRainDrops@@@@, type descriptor 0x1403c4b10. */
    struct UCBConstants2@ShaderRainDrops block; /* The uploaded block: 0x8 bytes = 0x30 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x8 -> 0x10). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants3@ShaderGlitch> ConstantBuffer<UCBConstants3@ShaderGlitch>, *PConstantBuffer<UCBConstants3@ShaderGlitch>;

typedef struct UCBConstants3@ShaderGlitch UCBConstants3@ShaderGlitch, *PUCBConstants3@ShaderGlitch;

struct UCBConstants3@ShaderGlitch {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param1; /* Bound at cb+0x24 by Effect_AddFloatParamBound(effect, cb+0x24) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param2; /* Bound at cb+0x28 by Effect_AddFloatParamBound(effect, cb+0x28) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param3; /* Bound at cb+0x2c by Effect_AddFloatParamBound(effect, cb+0x2c) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param4; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param5; /* Bound at cb+0x34 by Effect_AddFloatParamBound(effect, cb+0x34) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param6; /* Bound at cb+0x38 by Effect_AddFloatParamBound(effect, cb+0x38) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param7; /* Bound at cb+0x3c by Effect_AddFloatParamBound(effect, cb+0x3c) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
};

struct ConstantBuffer<UCBConstants3@ShaderGlitch> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderGlitch and bind slot 3; the concrete table 0x140357ed8 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants3@ShaderGlitch@@@@, type descriptor 0x1403c4450. */
    struct UCBConstants3@ShaderGlitch block; /* The uploaded block: 0x20 bytes = 0x48 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x20, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x20 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants3@ShaderPrebloomAndOutline> ConstantBuffer<UCBConstants3@ShaderPrebloomAndOutline>, *PConstantBuffer<UCBConstants3@ShaderPrebloomAndOutline>;

typedef struct UCBConstants3@ShaderPrebloomAndOutline UCBConstants3@ShaderPrebloomAndOutline, *PUCBConstants3@ShaderPrebloomAndOutline;

struct UCBConstants3@ShaderPrebloomAndOutline {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderPrebloomAndOutline_Init 0x140097f40: a ShaderParamVectorNew over 4 floats. */
    float param1; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderPrebloomAndOutline_Init 0x140097f40: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x14[4]; /* Tail of the block: no ShaderParam*New in ShaderPrebloomAndOutline_Init 0x140097f40 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 24 bytes while the bound parameters end at 0x14. */
};

struct ConstantBuffer<UCBConstants3@ShaderPrebloomAndOutline> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderPrebloomAndOutline and bind slot 2; the concrete table 0x1403586e0 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants3@ShaderPrebloomAndOutline@@@@, type descriptor 0x1403c4880. */
    struct UCBConstants3@ShaderPrebloomAndOutline block; /* The uploaded block: 0x18 bytes = 0x40 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x20, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x18 -> 0x20). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x20 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants3@ShaderPrebloomAndOutlineLOD> ConstantBuffer<UCBConstants3@ShaderPrebloomAndOutlineLOD>, *PConstantBuffer<UCBConstants3@ShaderPrebloomAndOutlineLOD>;

typedef struct UCBConstants3@ShaderPrebloomAndOutlineLOD UCBConstants3@ShaderPrebloomAndOutlineLOD, *PUCBConstants3@ShaderPrebloomAndOutlineLOD;

struct UCBConstants3@ShaderPrebloomAndOutlineLOD {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0: a ShaderParamVectorNew over 4 floats. */
    float param1; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x14[4]; /* Tail of the block: no ShaderParam*New in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 24 bytes while the bound parameters end at 0x14. */
};

struct ConstantBuffer<UCBConstants3@ShaderPrebloomAndOutlineLOD> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderPrebloomAndOutlineLOD and bind slot 2; the concrete table 0x140358838 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants3@ShaderPrebloomAndOutlineLOD@@@@, type descriptor 0x1403c49d0. */
    struct UCBConstants3@ShaderPrebloomAndOutlineLOD block; /* The uploaded block: 0x18 bytes = 0x40 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x20, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x18 -> 0x20). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x20 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderBackground> ConstantBuffer<UCBConstants@ShaderBackground>, *PConstantBuffer<UCBConstants@ShaderBackground>;

typedef struct UCBConstants@ShaderBackground UCBConstants@ShaderBackground, *PUCBConstants@ShaderBackground;

struct UCBConstants@ShaderBackground {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderBackground_Init 0x140089760: a ShaderParamVectorNew over 4 floats. */
    float param1[4]; /* Bound at cb+0x30 by Effect_AddVectorParamBound(effect, cb+0x30) in ShaderBackground_Init 0x140089760: a ShaderParamVectorNew over 4 floats. */
    float param2[4]; /* Bound at cb+0x40 by Effect_AddVectorParamBound(effect, cb+0x40) in ShaderBackground_Init 0x140089760: a ShaderParamVectorNew over 4 floats. */
    float param3[4]; /* Bound at cb+0x50 by Effect_AddVectorParamBound(effect, cb+0x50) in ShaderBackground_Init 0x140089760: a ShaderParamVectorNew over 4 floats. */
    float param4[4]; /* Bound at cb+0x60 by Effect_AddVectorParamBound(effect, cb+0x60) in ShaderBackground_Init 0x140089760: a ShaderParamVectorNew over 4 floats. */
    float param5[4]; /* Bound at cb+0x70 by Effect_AddVectorParamBound(effect, cb+0x70) in ShaderBackground_Init 0x140089760: a ShaderParamVectorNew over 4 floats. */
    float param6[4]; /* Bound at cb+0x80 by Effect_AddVectorParamBound(effect, cb+0x80) in ShaderBackground_Init 0x140089760: a ShaderParamVectorNew over 4 floats. */
    float param7[4]; /* Bound at cb+0x90 by Effect_AddVectorParamBound(effect, cb+0x90) in ShaderBackground_Init 0x140089760: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderBackground> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderBackground and bind slot 0; the concrete table 0x140356c38 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderBackground@@@@, type descriptor 0x1403c3ac0. */
    struct UCBConstants@ShaderBackground block; /* The uploaded block: 0x80 bytes = 0xa8 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x80, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x80 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderBloom> ConstantBuffer<UCBConstants@ShaderBloom>, *PConstantBuffer<UCBConstants@ShaderBloom>;

typedef struct UCBConstants@ShaderBloom UCBConstants@ShaderBloom, *PUCBConstants@ShaderBloom;

struct UCBConstants@ShaderBloom {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderBloom_Init 0x140089a80: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderBloom> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderBloom and bind slot 0; the concrete table 0x140356da0 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderBloom@@@@, type descriptor 0x1403c3b30. */
    struct UCBConstants@ShaderBloom block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderBlur> ConstantBuffer<UCBConstants@ShaderBlur>, *PConstantBuffer<UCBConstants@ShaderBlur>;

typedef struct UCBConstants@ShaderBlur UCBConstants@ShaderBlur, *PUCBConstants@ShaderBlur;

struct UCBConstants@ShaderBlur {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderBlur_Init 0x14008a590: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderBlur> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderBlur and bind slot 0; the concrete table 0x140356e88 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderBlur@@@@, type descriptor 0x1403c3ba0. */
    struct UCBConstants@ShaderBlur block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderClouds> ConstantBuffer<UCBConstants@ShaderClouds>, *PConstantBuffer<UCBConstants@ShaderClouds>;

typedef struct UCBConstants@ShaderClouds UCBConstants@ShaderClouds, *PUCBConstants@ShaderClouds;

struct UCBConstants@ShaderClouds {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderClouds_Init 0x14008aca0: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderClouds> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderClouds and bind slot 0; the concrete table 0x140356fc0 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderClouds@@@@, type descriptor 0x1403c3c10. */
    struct UCBConstants@ShaderClouds block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderColor> ConstantBuffer<UCBConstants@ShaderColor>, *PConstantBuffer<UCBConstants@ShaderColor>;

typedef struct UCBConstants@ShaderColor UCBConstants@ShaderColor, *PUCBConstants@ShaderColor;

struct UCBConstants@ShaderColor {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderColor_Init 0x14008bdf0: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderColor> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderColor and bind slot 0; the concrete table 0x1403570b0 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderColor@@@@, type descriptor 0x1403c3c80. */
    struct UCBConstants@ShaderColor block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderDeferringClose> ConstantBuffer<UCBConstants@ShaderDeferringClose>, *PConstantBuffer<UCBConstants@ShaderDeferringClose>;

typedef struct UCBConstants@ShaderDeferringClose UCBConstants@ShaderDeferringClose, *PUCBConstants@ShaderDeferringClose;

struct UCBConstants@ShaderDeferringClose {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderDeferringClose_Init 0x14008d6e0: a ShaderParamVectorNew over 4 floats. */
    float param1; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderDeferringClose_Init 0x14008d6e0: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x14[4]; /* Tail of the block: no ShaderParam*New in ShaderDeferringClose_Init 0x14008d6e0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 24 bytes while the bound parameters end at 0x14. */
};

struct ConstantBuffer<UCBConstants@ShaderDeferringClose> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDeferringClose and bind slot 0; the concrete table 0x1403572f8 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderDeferringClose@@@@, type descriptor 0x1403c3d20. */
    struct UCBConstants@ShaderDeferringClose block; /* The uploaded block: 0x18 bytes = 0x40 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x20, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x18 -> 0x20). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x20 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderDeferringCloseAndPrebloom> ConstantBuffer<UCBConstants@ShaderDeferringCloseAndPrebloom>, *PConstantBuffer<UCBConstants@ShaderDeferringCloseAndPrebloom>;

typedef struct UCBConstants@ShaderDeferringCloseAndPrebloom UCBConstants@ShaderDeferringCloseAndPrebloom, *PUCBConstants@ShaderDeferringCloseAndPrebloom;

struct UCBConstants@ShaderDeferringCloseAndPrebloom {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderDeferringCloseAndPrebloom_Init 0x14008e900: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderDeferringCloseAndPrebloom> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDeferringCloseAndPrebloom and bind slot 0; the concrete table 0x140357478 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderDeferringCloseAndPrebloom@@@@, type descriptor 0x1403c3e10. */
    struct UCBConstants@ShaderDeferringCloseAndPrebloom block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderDeferringFarPrerendered> ConstantBuffer<UCBConstants@ShaderDeferringFarPrerendered>, *PConstantBuffer<UCBConstants@ShaderDeferringFarPrerendered>;

typedef struct UCBConstants@ShaderDeferringFarPrerendered UCBConstants@ShaderDeferringFarPrerendered, *PUCBConstants@ShaderDeferringFarPrerendered;

struct UCBConstants@ShaderDeferringFarPrerendered {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorNew over 4 floats. */
    float param1[8]; /* Bound at cb+0x30 by Shader_AddParam(effect, cb+0x30, 8) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0x30[96]; /* Not the target of any ShaderParam*New in ShaderDeferringFarPrerendered_Init 0x1400905b0; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param2[8]; /* Bound at cb+0xb0 by Shader_AddParam(effect, cb+0xb0, 8) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0xb0[96]; /* Not the target of any ShaderParam*New in ShaderDeferringFarPrerendered_Init 0x1400905b0; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param3[8]; /* Bound at cb+0x130 by Shader_AddParam(effect, cb+0x130, 8) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0x130[96]; /* Not the target of any ShaderParam*New in ShaderDeferringFarPrerendered_Init 0x1400905b0; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param4[4]; /* Bound at cb+0x1b0 by Effect_AddVectorParamBound(effect, cb+0x1b0) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorNew over 4 floats. */
    float param5[4]; /* Bound at cb+0x1c0 by Effect_AddVectorParamBound(effect, cb+0x1c0) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorNew over 4 floats. */
    float param6[4]; /* Bound at cb+0x1d0 by Effect_AddVectorParamBound(effect, cb+0x1d0) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorNew over 4 floats. */
    float param7[4]; /* Bound at cb+0x1e0 by Effect_AddVectorParamBound(effect, cb+0x1e0) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorNew over 4 floats. */
    int param8; /* Bound at cb+0x1f0 by Effect_AddIntParam(effect, cb+0x1f0) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a 4-byte int here (written through Property_SetInt). */
    undefined field_0x1d4[4]; /* Tail of the block: no ShaderParam*New in ShaderDeferringFarPrerendered_Init 0x1400905b0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 472 bytes while the bound parameters end at 0x1d4. */
};

struct ConstantBuffer<UCBConstants@ShaderDeferringFarPrerendered> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDeferringFarPrerendered and bind slot 0; the concrete table 0x140357758 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderDeferringFarPrerendered@@@@, type descriptor 0x1403c3f30. */
    struct UCBConstants@ShaderDeferringFarPrerendered block; /* The uploaded block: 0x1d8 bytes = 0x200 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x1e0, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x1d8 -> 0x1e0). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x1e0 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderDeferringFarStepness> ConstantBuffer<UCBConstants@ShaderDeferringFarStepness>, *PConstantBuffer<UCBConstants@ShaderDeferringFarStepness>;

typedef struct UCBConstants@ShaderDeferringFarStepness UCBConstants@ShaderDeferringFarStepness, *PUCBConstants@ShaderDeferringFarStepness;

struct UCBConstants@ShaderDeferringFarStepness {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderDeferringFarStepness_Init 0x140091390: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderDeferringFarStepness> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDeferringFarStepness and bind slot 0; the concrete table 0x140357858 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderDeferringFarStepness@@@@, type descriptor 0x1403c4020. */
    struct UCBConstants@ShaderDeferringFarStepness block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderDeferringSubscreen> ConstantBuffer<UCBConstants@ShaderDeferringSubscreen>, *PConstantBuffer<UCBConstants@ShaderDeferringSubscreen>;

typedef struct UCBConstants@ShaderDeferringSubscreen UCBConstants@ShaderDeferringSubscreen, *PUCBConstants@ShaderDeferringSubscreen;

struct UCBConstants@ShaderDeferringSubscreen {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderDeferringSubscreen_Init 0x140092400: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x4[4]; /* Tail of the block: no ShaderParam*New in ShaderDeferringSubscreen_Init 0x140092400 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 8 bytes while the bound parameters end at 0x4. */
};

struct ConstantBuffer<UCBConstants@ShaderDeferringSubscreen> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDeferringSubscreen and bind slot 0; the concrete table 0x140357a30 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderDeferringSubscreen@@@@, type descriptor 0x1403c40e0. */
    struct UCBConstants@ShaderDeferringSubscreen block; /* The uploaded block: 0x8 bytes = 0x30 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x8 -> 0x10). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderDithering> ConstantBuffer<UCBConstants@ShaderDithering>, *PConstantBuffer<UCBConstants@ShaderDithering>;

typedef struct UCBConstants@ShaderDithering UCBConstants@ShaderDithering, *PUCBConstants@ShaderDithering;

struct UCBConstants@ShaderDithering {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderDithering_Init 0x140093170: a ShaderParamVectorNew over 4 floats. */
    float param1; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderDithering_Init 0x140093170: a ShaderParamFloatNew writes a single float here. */
    float param2; /* Bound at cb+0x34 by Effect_AddFloatParamBound(effect, cb+0x34) in ShaderDithering_Init 0x140093170: a ShaderParamFloatNew writes a single float here. */
    float param3; /* Bound at cb+0x38 by Effect_AddFloatParamBound(effect, cb+0x38) in ShaderDithering_Init 0x140093170: a ShaderParamFloatNew writes a single float here. */
    float param4; /* Bound at cb+0x3c by Effect_AddFloatParamBound(effect, cb+0x3c) in ShaderDithering_Init 0x140093170: a ShaderParamFloatNew writes a single float here. */
    float param5; /* Bound at cb+0x40 by Effect_AddFloatParamBound(effect, cb+0x40) in ShaderDithering_Init 0x140093170: a ShaderParamFloatNew writes a single float here. */
    float param6; /* Bound at cb+0x44 by Effect_AddFloatParamBound(effect, cb+0x44) in ShaderDithering_Init 0x140093170: a ShaderParamFloatNew writes a single float here. */
    float param7; /* Bound at cb+0x48 by Effect_AddFloatParamBound(effect, cb+0x48) in ShaderDithering_Init 0x140093170: a ShaderParamFloatNew writes a single float here. */
    float param8; /* Bound at cb+0x4c by Effect_AddFloatParamBound(effect, cb+0x4c) in ShaderDithering_Init 0x140093170: a ShaderParamFloatNew writes a single float here. */
    int param9; /* Bound at cb+0x50 by Effect_AddIntParam(effect, cb+0x50) in ShaderDithering_Init 0x140093170: a 4-byte int here (written through Property_SetInt). */
    undefined field_0x34[4]; /* Tail of the block: no ShaderParam*New in ShaderDithering_Init 0x140093170 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 56 bytes while the bound parameters end at 0x34. */
};

struct ConstantBuffer<UCBConstants@ShaderDithering> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDithering and bind slot 0; the concrete table 0x140357c98 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderDithering@@@@, type descriptor 0x1403c41b0. */
    struct UCBConstants@ShaderDithering block; /* The uploaded block: 0x38 bytes = 0x60 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x40, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x38 -> 0x40). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x40 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderGlitch> ConstantBuffer<UCBConstants@ShaderGlitch>, *PConstantBuffer<UCBConstants@ShaderGlitch>;

typedef struct UCBConstants@ShaderGlitch UCBConstants@ShaderGlitch, *PUCBConstants@ShaderGlitch;

struct UCBConstants@ShaderGlitch {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param1; /* Bound at cb+0x24 by Effect_AddFloatParamBound(effect, cb+0x24) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    float param2; /* Bound at cb+0x28 by Effect_AddFloatParamBound(effect, cb+0x28) in ShaderGlitch_Init 0x1400942b0: a ShaderParamFloatNew writes a single float here. */
    undefined field_0xc[4]; /* Tail of the block: no ShaderParam*New in ShaderGlitch_Init 0x1400942b0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 16 bytes while the bound parameters end at 0xc. */
};

struct ConstantBuffer<UCBConstants@ShaderGlitch> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderGlitch and bind slot 1; the concrete table 0x140357ea8 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderGlitch@@@@, type descriptor 0x1403c43b0. */
    struct UCBConstants@ShaderGlitch block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderLighting> ConstantBuffer<UCBConstants@ShaderLighting>, *PConstantBuffer<UCBConstants@ShaderLighting>;

typedef struct UCBConstants@ShaderLighting UCBConstants@ShaderLighting, *PUCBConstants@ShaderLighting;

struct UCBConstants@ShaderLighting {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorNew over 4 floats. */
    float param1[8]; /* Bound at cb+0x30 by Shader_AddParam(effect, cb+0x30, 8) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0x30[96]; /* Not the target of any ShaderParam*New in ShaderLighting_Init 0x140094ce0; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param2[8]; /* Bound at cb+0xb0 by Shader_AddParam(effect, cb+0xb0, 8) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0xb0[96]; /* Not the target of any ShaderParam*New in ShaderLighting_Init 0x140094ce0; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param3[8]; /* Bound at cb+0x130 by Shader_AddParam(effect, cb+0x130, 8) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0x130[96]; /* Not the target of any ShaderParam*New in ShaderLighting_Init 0x140094ce0; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param4[4]; /* Bound at cb+0x1b0 by Effect_AddVectorParamBound(effect, cb+0x1b0) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorNew over 4 floats. */
    float param5[4]; /* Bound at cb+0x1c0 by Effect_AddVectorParamBound(effect, cb+0x1c0) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorNew over 4 floats. */
    float param6[4]; /* Bound at cb+0x1d0 by Effect_AddVectorParamBound(effect, cb+0x1d0) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorNew over 4 floats. */
    float param7[4]; /* Bound at cb+0x1e0 by Effect_AddVectorParamBound(effect, cb+0x1e0) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorNew over 4 floats. */
    float param8[4]; /* Bound at cb+0x1f0 by Effect_AddVectorParamBound(effect, cb+0x1f0) in ShaderLighting_Init 0x140094ce0: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderLighting> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderLighting and bind slot 0; the concrete table 0x140357fe8 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderLighting@@@@, type descriptor 0x1403c44c0. */
    struct UCBConstants@ShaderLighting block; /* The uploaded block: 0x1e0 bytes = 0x208 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x1e0, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x1e0 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderLightingMap> ConstantBuffer<UCBConstants@ShaderLightingMap>, *PConstantBuffer<UCBConstants@ShaderLightingMap>;

typedef struct UCBConstants@ShaderLightingMap UCBConstants@ShaderLightingMap, *PUCBConstants@ShaderLightingMap;

struct UCBConstants@ShaderLightingMap {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorNew over 4 floats. */
    float param1[8]; /* Bound at cb+0x30 by Shader_AddParam(effect, cb+0x30, 8) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0x30[96]; /* Not the target of any ShaderParam*New in ShaderLightingMap_Init 0x140095810; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param2[8]; /* Bound at cb+0xb0 by Shader_AddParam(effect, cb+0xb0, 8) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0xb0[96]; /* Not the target of any ShaderParam*New in ShaderLightingMap_Init 0x140095810; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param3[8]; /* Bound at cb+0x130 by Shader_AddParam(effect, cb+0x130, 8) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorArrayNew over 8 consecutive floats. */
    undefined field_0x130[96]; /* Not the target of any ShaderParam*New in ShaderLightingMap_Init 0x140095810; these 96 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param4[4]; /* Bound at cb+0x1b0 by Effect_AddVectorParamBound(effect, cb+0x1b0) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorNew over 4 floats. */
    float param5[4]; /* Bound at cb+0x1c0 by Effect_AddVectorParamBound(effect, cb+0x1c0) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorNew over 4 floats. */
    float param6[4]; /* Bound at cb+0x1d0 by Effect_AddVectorParamBound(effect, cb+0x1d0) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorNew over 4 floats. */
    float param7[4]; /* Bound at cb+0x1e0 by Effect_AddVectorParamBound(effect, cb+0x1e0) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorNew over 4 floats. */
    float param8[4]; /* Bound at cb+0x1f0 by Effect_AddVectorParamBound(effect, cb+0x1f0) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorNew over 4 floats. */
    float param9[4]; /* Bound at cb+0x200 by Effect_AddVectorParamBound(effect, cb+0x200) in ShaderLightingMap_Init 0x140095810: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderLightingMap> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderLightingMap and bind slot 0; the concrete table 0x140358128 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderLightingMap@@@@, type descriptor 0x1403c4530. */
    struct UCBConstants@ShaderLightingMap block; /* The uploaded block: 0x1f0 bytes = 0x218 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x1f0, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x1f0 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderMapPostProcessing> ConstantBuffer<UCBConstants@ShaderMapPostProcessing>, *PConstantBuffer<UCBConstants@ShaderMapPostProcessing>;

typedef struct UCBConstants@ShaderMapPostProcessing UCBConstants@ShaderMapPostProcessing, *PUCBConstants@ShaderMapPostProcessing;

struct UCBConstants@ShaderMapPostProcessing {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamVectorNew over 4 floats. */
    float param1; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamFloatNew writes a single float here. */
    float param2; /* Bound at cb+0x34 by Effect_AddFloatParamBound(effect, cb+0x34) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamFloatNew writes a single float here. */
    float param3; /* Bound at cb+0x38 by Effect_AddFloatParamBound(effect, cb+0x38) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamFloatNew writes a single float here. */
    float param4; /* Bound at cb+0x3c by Effect_AddFloatParamBound(effect, cb+0x3c) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamFloatNew writes a single float here. */
    float param5; /* Bound at cb+0x40 by Effect_AddFloatParamBound(effect, cb+0x40) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamFloatNew writes a single float here. */
    float param6; /* Bound at cb+0x44 by Effect_AddFloatParamBound(effect, cb+0x44) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamFloatNew writes a single float here. */
    float param7; /* Bound at cb+0x48 by Effect_AddFloatParamBound(effect, cb+0x48) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamFloatNew writes a single float here. */
    float param8; /* Bound at cb+0x4c by Effect_AddFloatParamBound(effect, cb+0x4c) in ShaderMapPostProcessing_Init 0x14008b820: a ShaderParamFloatNew writes a single float here. */
    int param9; /* Bound at cb+0x50 by Effect_AddIntParam(effect, cb+0x50) in ShaderMapPostProcessing_Init 0x14008b820: a 4-byte int here (written through Property_SetInt). */
    undefined field_0x34[4]; /* Tail of the block: no ShaderParam*New in ShaderMapPostProcessing_Init 0x14008b820 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 56 bytes while the bound parameters end at 0x34. */
};

struct ConstantBuffer<UCBConstants@ShaderMapPostProcessing> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderMapPostProcessing and bind slot 0; the concrete table 0x140358238 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderMapPostProcessing@@@@, type descriptor 0x1403c45b0. */
    struct UCBConstants@ShaderMapPostProcessing block; /* The uploaded block: 0x38 bytes = 0x60 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x40, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x38 -> 0x40). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x40 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderOutline> ConstantBuffer<UCBConstants@ShaderOutline>, *PConstantBuffer<UCBConstants@ShaderOutline>;

typedef struct UCBConstants@ShaderOutline UCBConstants@ShaderOutline, *PUCBConstants@ShaderOutline;

struct UCBConstants@ShaderOutline {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderOutline_Init 0x140096760: a ShaderParamFloatNew writes a single float here. */
    float param1; /* Bound at cb+0x24 by Effect_AddFloatParamBound(effect, cb+0x24) in ShaderOutline_Init 0x140096760: a ShaderParamFloatNew writes a single float here. */
};

struct ConstantBuffer<UCBConstants@ShaderOutline> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderOutline and bind slot 0; the concrete table 0x140358310 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderOutline@@@@, type descriptor 0x1403c4630. */
    struct UCBConstants@ShaderOutline block; /* The uploaded block: 0x8 bytes = 0x30 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x8 -> 0x10). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderPost> ConstantBuffer<UCBConstants@ShaderPost>, *PConstantBuffer<UCBConstants@ShaderPost>;

typedef struct UCBConstants@ShaderPost UCBConstants@ShaderPost, *PUCBConstants@ShaderPost;

struct UCBConstants@ShaderPost {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderPost_Init 0x140097000: a ShaderParamVectorNew over 4 floats. */
    float param1[4]; /* Bound at cb+0x30 by Effect_AddVectorParamBound(effect, cb+0x30) in ShaderPost_Init 0x140097000: a ShaderParamVectorNew over 4 floats. */
    float param2[4]; /* Bound at cb+0x40 by Effect_AddVectorParamBound(effect, cb+0x40) in ShaderPost_Init 0x140097000: a ShaderParamVectorNew over 4 floats. */
};

struct ConstantBuffer<UCBConstants@ShaderPost> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderPost and bind slot 0; the concrete table 0x140358410 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderPost@@@@, type descriptor 0x1403c46f0. */
    struct UCBConstants@ShaderPost block; /* The uploaded block: 0x30 bytes = 0x58 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x30, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x30 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderPrebloom> ConstantBuffer<UCBConstants@ShaderPrebloom>, *PConstantBuffer<UCBConstants@ShaderPrebloom>;

typedef struct UCBConstants@ShaderPrebloom UCBConstants@ShaderPrebloom, *PUCBConstants@ShaderPrebloom;

struct UCBConstants@ShaderPrebloom {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderPrebloom_Init 0x140097360: a ShaderParamFloatNew writes a single float here. */
    float param1; /* Bound at cb+0x24 by Effect_AddFloatParamBound(effect, cb+0x24) in ShaderPrebloom_Init 0x140097360: a ShaderParamFloatNew writes a single float here. */
};

struct ConstantBuffer<UCBConstants@ShaderPrebloom> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderPrebloom and bind slot 0; the concrete table 0x1403584f8 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderPrebloom@@@@, type descriptor 0x1403c4760. */
    struct UCBConstants@ShaderPrebloom block; /* The uploaded block: 0x8 bytes = 0x30 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x8 -> 0x10). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderPrebloomAndOutline> ConstantBuffer<UCBConstants@ShaderPrebloomAndOutline>, *PConstantBuffer<UCBConstants@ShaderPrebloomAndOutline>;

typedef struct UCBConstants@ShaderPrebloomAndOutline UCBConstants@ShaderPrebloomAndOutline, *PUCBConstants@ShaderPrebloomAndOutline;

struct UCBConstants@ShaderPrebloomAndOutline {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderPrebloomAndOutline_Init 0x140097f40: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x4[4]; /* Tail of the block: no ShaderParam*New in ShaderPrebloomAndOutline_Init 0x140097f40 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 8 bytes while the bound parameters end at 0x4. */
};

struct ConstantBuffer<UCBConstants@ShaderPrebloomAndOutline> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderPrebloomAndOutline and bind slot 0; the concrete table 0x1403586b0 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderPrebloomAndOutline@@@@, type descriptor 0x1403c47e0. */
    struct UCBConstants@ShaderPrebloomAndOutline block; /* The uploaded block: 0x8 bytes = 0x30 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x8 -> 0x10). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderPrebloomAndOutlineLOD> ConstantBuffer<UCBConstants@ShaderPrebloomAndOutlineLOD>, *PConstantBuffer<UCBConstants@ShaderPrebloomAndOutlineLOD>;

typedef struct UCBConstants@ShaderPrebloomAndOutlineLOD UCBConstants@ShaderPrebloomAndOutlineLOD, *PUCBConstants@ShaderPrebloomAndOutlineLOD;

struct UCBConstants@ShaderPrebloomAndOutlineLOD {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x4[4]; /* Tail of the block: no ShaderParam*New in ShaderPrebloomAndOutlineLOD_Init 0x1400990b0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 8 bytes while the bound parameters end at 0x4. */
};

struct ConstantBuffer<UCBConstants@ShaderPrebloomAndOutlineLOD> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderPrebloomAndOutlineLOD and bind slot 0; the concrete table 0x140358808 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderPrebloomAndOutlineLOD@@@@, type descriptor 0x1403c4910. */
    struct UCBConstants@ShaderPrebloomAndOutlineLOD block; /* The uploaded block: 0x8 bytes = 0x30 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x8 -> 0x10). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderRadialBlur> ConstantBuffer<UCBConstants@ShaderRadialBlur>, *PConstantBuffer<UCBConstants@ShaderRadialBlur>;

typedef struct UCBConstants@ShaderRadialBlur UCBConstants@ShaderRadialBlur, *PUCBConstants@ShaderRadialBlur;

struct UCBConstants@ShaderRadialBlur {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderRadialBlur_Init 0x1400961e0: a ShaderParamVectorNew over 4 floats. */
    float param1; /* Bound at cb+0x30 by Effect_AddFloatParamBound(effect, cb+0x30) in ShaderRadialBlur_Init 0x1400961e0: a ShaderParamFloatNew writes a single float here. */
    float param2; /* Bound at cb+0x34 by Effect_AddFloatParamBound(effect, cb+0x34) in ShaderRadialBlur_Init 0x1400961e0: a ShaderParamFloatNew writes a single float here. */
    float param3; /* Bound at cb+0x38 by Effect_AddFloatParamBound(effect, cb+0x38) in ShaderRadialBlur_Init 0x1400961e0: a ShaderParamFloatNew writes a single float here. */
    float param4; /* Bound at cb+0x3c by Effect_AddFloatParamBound(effect, cb+0x3c) in ShaderRadialBlur_Init 0x1400961e0: a ShaderParamFloatNew writes a single float here. */
    float param5; /* Bound at cb+0x40 by Effect_AddFloatParamBound(effect, cb+0x40) in ShaderRadialBlur_Init 0x1400961e0: a ShaderParamFloatNew writes a single float here. */
    float param6; /* Bound at cb+0x44 by Effect_AddFloatParamBound(effect, cb+0x44) in ShaderRadialBlur_Init 0x1400961e0: a ShaderParamFloatNew writes a single float here. */
};

struct ConstantBuffer<UCBConstants@ShaderRadialBlur> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderRadialBlur and bind slot 0; the concrete table 0x140358928 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderRadialBlur@@@@, type descriptor 0x1403c4a50. */
    struct UCBConstants@ShaderRadialBlur block; /* The uploaded block: 0x28 bytes = 0x50 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x30, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x28 -> 0x30). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x30 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderRainDrops> ConstantBuffer<UCBConstants@ShaderRainDrops>, *PConstantBuffer<UCBConstants@ShaderRainDrops>;

typedef struct UCBConstants@ShaderRainDrops UCBConstants@ShaderRainDrops, *PUCBConstants@ShaderRainDrops;

struct UCBConstants@ShaderRainDrops {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderRainDrops_Init 0x14009a3a0: a ShaderParamFloatNew writes a single float here. */
    float param1; /* Bound at cb+0x24 by Effect_AddFloatParamBound(effect, cb+0x24) in ShaderRainDrops_Init 0x14009a3a0: a ShaderParamFloatNew writes a single float here. */
    float param2; /* Bound at cb+0x28 by Effect_AddFloatParamBound(effect, cb+0x28) in ShaderRainDrops_Init 0x14009a3a0: a ShaderParamFloatNew writes a single float here. */
    undefined field_0xc[4]; /* Tail of the block: no ShaderParam*New in ShaderRainDrops_Init 0x14009a3a0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 16 bytes while the bound parameters end at 0xc. */
};

struct ConstantBuffer<UCBConstants@ShaderRainDrops> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderRainDrops and bind slot 0; the concrete table 0x140358a10 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderRainDrops@@@@, type descriptor 0x1403c4ac0. */
    struct UCBConstants@ShaderRainDrops block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderShadowMapping> ConstantBuffer<UCBConstants@ShaderShadowMapping>, *PConstantBuffer<UCBConstants@ShaderShadowMapping>;

typedef struct UCBConstants@ShaderShadowMapping UCBConstants@ShaderShadowMapping, *PUCBConstants@ShaderShadowMapping;

struct UCBConstants@ShaderShadowMapping {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderShadowMapping_Init 0x14009a790: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x4[4]; /* Tail of the block: no ShaderParam*New in ShaderShadowMapping_Init 0x14009a790 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 8 bytes while the bound parameters end at 0x4. */
};

struct ConstantBuffer<UCBConstants@ShaderShadowMapping> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderShadowMapping and bind slot 0; the concrete table 0x140358b38 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderShadowMapping@@@@, type descriptor 0x1403c4b90. */
    struct UCBConstants@ShaderShadowMapping block; /* The uploaded block: 0x8 bytes = 0x30 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x8 -> 0x10). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderShockwave> ConstantBuffer<UCBConstants@ShaderShockwave>, *PConstantBuffer<UCBConstants@ShaderShockwave>;

typedef struct UCBConstants@ShaderShockwave UCBConstants@ShaderShockwave, *PUCBConstants@ShaderShockwave;

struct UCBConstants@ShaderShockwave {
    float param0; /* Bound at cb+0x20 by Effect_AddFloatParamBound(effect, cb+0x20) in ShaderShockwave_Init 0x14009ae40: a ShaderParamFloatNew writes a single float here. */
    float param1; /* Bound at cb+0x24 by Effect_AddFloatParamBound(effect, cb+0x24) in ShaderShockwave_Init 0x14009ae40: a ShaderParamFloatNew writes a single float here. */
    float param2; /* Bound at cb+0x28 by Effect_AddFloatParamBound(effect, cb+0x28) in ShaderShockwave_Init 0x14009ae40: a ShaderParamFloatNew writes a single float here. */
    undefined field_0xc[4]; /* Tail of the block: no ShaderParam*New in ShaderShockwave_Init 0x14009ae40 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 16 bytes while the bound parameters end at 0xc. */
};

struct ConstantBuffer<UCBConstants@ShaderShockwave> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderShockwave and bind slot 0; the concrete table 0x140358c18 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderShockwave@@@@, type descriptor 0x1403c4c10. */
    struct UCBConstants@ShaderShockwave block; /* The uploaded block: 0x10 bytes = 0x38 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstants@ShaderShockwaveTemplate> ConstantBuffer<UCBConstants@ShaderShockwaveTemplate>, *PConstantBuffer<UCBConstants@ShaderShockwaveTemplate>;

typedef struct UCBConstants@ShaderShockwaveTemplate UCBConstants@ShaderShockwaveTemplate, *PUCBConstants@ShaderShockwaveTemplate;

struct UCBConstants@ShaderShockwaveTemplate {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderShockwaveTemplate_Init 0x14009b4b0: a ShaderParamVectorNew over 4 floats. */
    float param1[4]; /* Bound at cb+0x30 by Effect_AddVectorParamBound(effect, cb+0x30) in ShaderShockwaveTemplate_Init 0x14009b4b0: a ShaderParamVectorNew over 4 floats. */
    float param2; /* Bound at cb+0x40 by Effect_AddFloatParamBound(effect, cb+0x40) in ShaderShockwaveTemplate_Init 0x14009b4b0: a ShaderParamFloatNew writes a single float here. */
    undefined field_0x24[4]; /* Tail of the block: no ShaderParam*New in ShaderShockwaveTemplate_Init 0x14009b4b0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 40 bytes while the bound parameters end at 0x24. */
};

struct ConstantBuffer<UCBConstants@ShaderShockwaveTemplate> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderShockwaveTemplate and bind slot 0; the concrete table 0x140358d00 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstants@ShaderShockwaveTemplate@@@@, type descriptor 0x1403c4c90. */
    struct UCBConstants@ShaderShockwaveTemplate block; /* The uploaded block: 0x28 bytes = 0x50 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x30, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x28 -> 0x30). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x30 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstantsVertex@ShaderDeferringCloseAndPrebloom> ConstantBuffer<UCBConstantsVertex@ShaderDeferringCloseAndPrebloom>, *PConstantBuffer<UCBConstantsVertex@ShaderDeferringCloseAndPrebloom>;

typedef struct UCBConstantsVertex@ShaderDeferringCloseAndPrebloom UCBConstantsVertex@ShaderDeferringCloseAndPrebloom, *PUCBConstantsVertex@ShaderDeferringCloseAndPrebloom;

struct UCBConstantsVertex@ShaderDeferringCloseAndPrebloom {
    int param0; /* Bound at cb+0x20 by Effect_AddIntParam(effect, cb+0x20) in ShaderDeferringCloseAndPrebloom_Init 0x14008e900: a 4-byte int here (written through Property_SetInt). */
    undefined field_0x4[4]; /* Tail of the block: no ShaderParam*New in ShaderDeferringCloseAndPrebloom_Init 0x14008e900 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 8 bytes while the bound parameters end at 0x4. */
};

struct ConstantBuffer<UCBConstantsVertex@ShaderDeferringCloseAndPrebloom> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDeferringCloseAndPrebloom and bind slot 1; the concrete table 0x140357460 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstantsVertex@ShaderDeferringCloseAndPrebloom@@@@, type descriptor 0x1403c3db0. */
    struct UCBConstantsVertex@ShaderDeferringCloseAndPrebloom block; /* The uploaded block: 0x8 bytes = 0x30 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x10, i.e. the same value rounded up to the 16-byte boundary D3D requires (0x8 -> 0x10). Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x10 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBConstantsVertex@ShaderDeferringFarPrerendered> ConstantBuffer<UCBConstantsVertex@ShaderDeferringFarPrerendered>, *PConstantBuffer<UCBConstantsVertex@ShaderDeferringFarPrerendered>;

typedef struct UCBConstantsVertex@ShaderDeferringFarPrerendered UCBConstantsVertex@ShaderDeferringFarPrerendered, *PUCBConstantsVertex@ShaderDeferringFarPrerendered;

struct UCBConstantsVertex@ShaderDeferringFarPrerendered {
    float param0[4]; /* Bound at cb+0x20 by Effect_AddVectorParamBound(effect, cb+0x20) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorNew over 4 floats. */
    float param1[3]; /* Bound at cb+0x30 by Shader_AddParam(effect, cb+0x30, 3) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorArrayNew over 3 consecutive floats. */
    undefined field_0x1c[36]; /* Not the target of any ShaderParam*New in ShaderDeferringFarPrerendered_Init 0x1400905b0; these 36 bytes are uploaded with the block but nothing in the decompiled paths writes them. */
    float param2[3]; /* Bound at cb+0x60 by Shader_AddParam(effect, cb+0x60, 3) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorArrayNew over 3 consecutive floats. */
    undefined field_0x4c[36]; /* Tail of the block: no ShaderParam*New in ShaderDeferringFarPrerendered_Init 0x1400905b0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 112 bytes while the bound parameters end at 0x4c. */
};

struct ConstantBuffer<UCBConstantsVertex@ShaderDeferringFarPrerendered> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDeferringFarPrerendered and bind slot 1; the concrete table 0x140357740 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBConstantsVertex@ShaderDeferringFarPrerendered@@@@, type descriptor 0x1403c3ed0. */
    struct UCBConstantsVertex@ShaderDeferringFarPrerendered block; /* The uploaded block: 0x70 bytes = 0x98 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x70, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x70 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBMatrix@Effect> ConstantBuffer<UCBMatrix@Effect>, *PConstantBuffer<UCBMatrix@Effect>;

typedef struct UCBMatrix@Effect UCBMatrix@Effect, *PUCBMatrix@Effect;

struct UCBMatrix@Effect {
    float param0[16]; /* Bound at cb+0x20 by Effect_AddMatrixParam 0x140087710 in Effect_SetMatrixParam 0x140088650, which builds this buffer with EffectMatrixConstantBuffer_Constructor (a ShaderParamMatrixNew over 16 floats). */
};

struct ConstantBuffer<UCBMatrix@Effect> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning Effect and bind slot passed by Effect_SetMatrixParam 0x140088650 (its second argument, 0 at the only call site); the concrete table 0x140356ad8 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBMatrix@Effect@@@@, type descriptor 0x1403c39d0. */
    struct UCBMatrix@Effect block; /* The uploaded block: 0x40 bytes = 0x68 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x40, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x40 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ConstantBuffer<UCBShading@ShaderDeferringFarPrerendered> ConstantBuffer<UCBShading@ShaderDeferringFarPrerendered>, *PConstantBuffer<UCBShading@ShaderDeferringFarPrerendered>;

typedef struct UCBShading@ShaderDeferringFarPrerendered UCBShading@ShaderDeferringFarPrerendered, *PUCBShading@ShaderDeferringFarPrerendered;

struct UCBShading@ShaderDeferringFarPrerendered {
    float param0[5]; /* Bound at cb+0x20 by Shader_AddParam(effect, cb+0x20, 5) in ShaderDeferringFarPrerendered_Init 0x1400905b0: a ShaderParamVectorArrayNew over 5 consecutive floats. */
    undefined field_0x14[60]; /* Tail of the block: no ShaderParam*New in ShaderDeferringFarPrerendered_Init 0x1400905b0 binds here. D3D11 requires ByteWidth to be a multiple of 16, so the upload is 80 bytes while the bound parameters end at 0x14. */
};

struct ConstantBuffer<UCBShading@ShaderDeferringFarPrerendered> {
    struct ShaderData base; /* ShaderData header (0x20). ShaderData_Constructor 0x14009f930 stores the device, the owning ShaderDeferringFarPrerendered and bind slot 1; the concrete table 0x140357770 installed directly afterwards overwrites vfTable. RTTI .?AV?$ConstantBuffer@UCBShading@ShaderDeferringFarPrerendered@@@@, type descriptor 0x1403c3f90. */
    struct UCBShading@ShaderDeferringFarPrerendered block; /* The uploaded block: 0x50 bytes = 0x78 (New() immediate) - 0x28, and the D3D11_BUFFER_DESC.ByteWidth is 0x50, i.e. the same value rounded up to the 16-byte boundary D3D requires. Each member is a region some ShaderParam*New writes into. */
    void *buffer; /* ID3D11Buffer: the out-pointer of ID3D11Device::CreateBuffer (device vtable +0x18) whose 24-byte D3D11_BUFFER_DESC with ByteWidth 0x50 and BindFlags 4 (CONSTANT_BUFFER) is built immediately before the call. The decompiler drops that fourth argument; the instruction stream at 0x140094e78 shows it is &buffer (LEA R9,[RSI+0x200]), i.e. the last qword of the allocation. */
};

typedef struct ShaderParamFloatNew ShaderParamFloatNew, *PShaderParamFloatNew;

struct ShaderParamFloatNew {
    struct ShaderParamNew base; /* Parent proven by 0x14009f960: it writes the three base members (+0x08 owner, +0x10 owning flag, +0x18 value) and then installs vtable 0x1403591e0. The class adds no member of its own - the value it wraps is New(4) in its constructor for a single float - and the factory allocates New(0x20) (Effect_AddFloatParam 0x140087510 / Effect_AddVectorParam 0x140087590 / Effect_AddIntParam 0x140087690 / Effect_AddMatrixParam 0x140087710), so base alone covers the object. */
};

typedef struct ShaderParamIntNew ShaderParamIntNew, *PShaderParamIntNew;

struct ShaderParamIntNew {
    struct ShaderParamNew base; /* Parent proven by 0x14009f9c0: it writes the three base members (+0x08 owner, +0x10 owning flag, +0x18 value) and then installs vtable 0x1403591c8. The class adds no member of its own - the value it wraps is the caller's address (Effect_AddIntParam 0x140087690 passes the constant-buffer field) - and the factory allocates New(0x20) (Effect_AddFloatParam 0x140087510 / Effect_AddVectorParam 0x140087590 / Effect_AddIntParam 0x140087690 / Effect_AddMatrixParam 0x140087710), so base alone covers the object. */
};

typedef struct ShaderParamMatrixNew ShaderParamMatrixNew, *PShaderParamMatrixNew;

struct ShaderParamMatrixNew {
    struct ShaderParamNew base; /* Parent proven by 0x14009f9e0: it writes the three base members (+0x08 owner, +0x10 owning flag, +0x18 value) and then installs vtable 0x140359198. The class adds no member of its own - the value it wraps is the caller's address (Effect_AddMatrixParam 0x140087710) - and the factory allocates New(0x20) (Effect_AddFloatParam 0x140087510 / Effect_AddVectorParam 0x140087590 / Effect_AddIntParam 0x140087690 / Effect_AddMatrixParam 0x140087710), so base alone covers the object. */
};

typedef struct ShaderParamTextureArrayNew ShaderParamTextureArrayNew, *PShaderParamTextureArrayNew;

struct ShaderParamTextureArrayNew {
    struct ShaderParamNew base; /* Parent proven by 0x14009fa00: it writes the base members, installs vtable 0x140359168 and then stores 0xffffffffffffffff at +0x20. Effect_AddTextureArrayParam 0x140087990 allocates New(0x28) (a ShaderResourceView is created first and becomes the base's value). */
    longlong textureHandle; /* Initialised to -1, i.e. "no resource bound", by the constructor; the value is a resource handle the parameter fills in when it commits. The exact handle kind (D3D view pointer vs. internal index) is not established, so the width is typed but the name stays descriptive. */
};

typedef struct ShaderParamTextureNew ShaderParamTextureNew, *PShaderParamTextureNew;

struct ShaderParamTextureNew {
    struct ShaderParamNew base; /* Parent proven by 0x14009fa30: it writes the base members, installs vtable 0x140359150 and then stores 0xffffffffffffffff at +0x20. Effect_AddTextureParam 0x1400878b0 allocates New(0x28) (a ShaderResourceView is created first and becomes the base's value). */
    longlong textureHandle; /* Initialised to -1, i.e. "no resource bound", by the constructor; the value is a resource handle the parameter fills in when it commits. The exact handle kind (D3D view pointer vs. internal index) is not established, so the width is typed but the name stays descriptive. */
};

typedef struct ShaderParamTextureVectorNew ShaderParamTextureVectorNew, *PShaderParamTextureVectorNew;

struct ShaderParamTextureVectorNew {
    struct ShaderParamNew base; /* Parent proven by ShaderParamTextureVectorNew_Constructor 0x14009fa60: base members, vtable 0x140359180, then three zeroed qwords. Effect_AddTextureVectorParam 0x140087a70 allocates New(0x38) - the only texture wrapper that does not create a ShaderResourceView first. */
    void *handle0; /* Cleared by the constructor; no writer was found in the decompiled paths, so what fills these three slots is unknown. */
    void *handle1; /* Cleared by the constructor; see handle0. */
    void *handle2; /* Cleared by the constructor; see handle0. */
};

typedef struct ShaderParamVectorArrayNew ShaderParamVectorArrayNew, *PShaderParamVectorArrayNew;

struct ShaderParamVectorArrayNew {
    struct ShaderParamNew base; /* Parent proven by ShaderParamVectorArrayNew_Constructor 0x14009fa90: base members, vtable 0x140359200, then the count at +0x20. Shader_AddParam 0x140087790 allocates New(0x28) and passes its third argument (the requested float count) straight into this member, so this is the parameter type behind every multi-float Shader_AddParam slot in the Shader* classes. */
    int valueCount; /* Number of consecutive floats this parameter mirrors, copied from Shader_AddParam's count argument (3, 5 or 8 at the call sites in 0x1400905b0 / 0x140094ce0 / 0x140095810). */
    undefined field_0x24[4]; /* Tail padding; only the dword at 0x20 is written. */
};

typedef struct ShaderParamVectorNew ShaderParamVectorNew, *PShaderParamVectorNew;

struct ShaderParamVectorNew {
    struct ShaderParamNew base; /* Parent proven by 0x14009fab0: it writes the three base members (+0x08 owner, +0x10 owning flag, +0x18 value) and then installs vtable 0x1403591b0. The class adds no member of its own - the value it wraps is New(0x10) in its constructor for a float4 - and the factory allocates New(0x20) (Effect_AddFloatParam 0x140087510 / Effect_AddVectorParam 0x140087590 / Effect_AddIntParam 0x140087690 / Effect_AddMatrixParam 0x140087710), so base alone covers the object. */
};

typedef struct ShaderResourceView ShaderResourceView, *PShaderResourceView;

struct ShaderResourceView {
    void *vfTable; /* Installed by the class constructor: 0x140359120 in ShaderResourceView_Constructor 0x14009fb10. Three slots (0x18 bytes: destructor, getter, committer); the eleven parameter vtables sit exactly 0x18 apart in .rdata, which is how the slot count is known. No <Class>VFTABLE composite exists for this family yet, and the toolkit cannot create function definitions for the slots, so the member stays void *. */
    void *device; /* Device wrapper, 2nd constructor argument (Effect.context at the call sites). */
    void *owner; /* Owning Effect, 3rd constructor argument. */
    int slot; /* Shader bind slot (t-register index), 4th constructor argument. */
    int elementCount; /* 5th constructor argument, the third parameter of the Effect_AddTexture*/AddTextureVectorParam wrapper (2 at every call site inspected). */
    undefined field_0x20[24]; /* Neither the constructor nor ShaderResourceView_NotifyChanged 0x14009ff80 initialises these 24 bytes; the object is New(0x38) in Effect_AddTextureParam/AddTextureArrayParam/AddTextureVectorParam (0x1400878b0, 0x140087990, 0x140087a70), so they are real members (most likely the D3D view and its staging state) with no proven layout. */
};

typedef struct VShaderVFTABLE VShaderVFTABLE, *PVShaderVFTABLE;

struct VShaderVFTABLE {
    pointer field0_0x0;
    pointer field1_0x8;
};

typedef struct Sound Sound, *PSound;

struct Sound { /* 0xb0-byte live sound-instance record. Length and identity come from playSFXSound? 0x1402e30e0, the only allocation site: New(0xb0) followed by Sound_Constructor 0x1402e27d0, and its fields are written immediately after by name/channel/handle/owner/flags/position. The record is polymorphic: +0 is a vtable pointer (0x140376598, slot 0 = 0x1402e2c10) and every use dispatches vtable[0](record, 1) as its scalar-deleting destructor. It is stored in the 13 global per-channel slot arrays (somethingAudio) and in the dying list DAT_147fc76a0. Last proven field ends at +0xac, so the 0xb0 allocation leaves no trailing hole. */
    void *vfTable; /* Points at 0x140376598 (Sound_Constructor stores it). Slot 0 = 0x1402e2c10 (Sound_Destructor), slot 1 = 0x140381060. No SoundVFTABLE composite exists and the slot count is unknown, so the field stays an untyped pointer. */
    struct EscadraName name; /* Sound_Constructor writes "undef" here (length 5 at +0x18, capacity 0xf at +0x20); playSFXSound? 0x1402e30e0 calls CopyString(record + 8, soundName, strlen) and resolves the sample from it through Media_GetOrCreateResource3. Sound_Destructor frees the buffer when maxLength (+0x20 in this record) > 0xf. */
    int channel; /* Channel index (0..12): playSFXSound? stores its channel argument; it selects the global slot array (somethingAudio + channel*8), the per-channel fade flag DAT_147fc7668 and the per-channel distance table DAT_1403c2c88. */
    int handle; /* HGE/BASS channel handle returned by the HGE play slot (+0x150). Sound_IsPlaying tests it != 0, every channel call passes it, Sound_Destructor stops it through HGE+0x200. */
    undefined field4_0x30[40]; /* Sound_Constructor writes five qwords of all-ones at +0x30/+0x38/+0x40/+0x48/+0x50 and nothing else reads or writes this range. Granularity (5 pointers, 10 ints, or pairs) is not proven, so it stays a hole. */
    float volume; /* Requested volume. Sound_Constructor zeroes it; playSFXSound? stores its 4th argument; Sound_CommitChannelPosition passes it as the initial gain to Camera_CenterOnPlayerFleet 0x1402e2da0, which scales it by the distance falloff; Sound_UpdateActiveChannels 0x1402e4dc0 decays it by frame_time_ * DAT_140352824 for dying records and destroys the record when it reaches <= 0. The eviction loop in playSFXSound? compares it to pick the quietest slot. */
    float pitch; /* Default 1.0f in Sound_Constructor. Camera_CenterOnPlayerFleet multiplies it by coreTimeWrap_ into the third out value, which Sound_CommitChannelPosition writes into the HGE channel slot +0x1e8. */
    float pan; /* Default 0. Initial value of Camera_CenterOnPlayerFleet's 6th argument; that function overwrites it with the normalized screen-x offset of the owner (or leaves it 0 when the owner is missing). */
    undefined field8_0x64[4]; /* Alignment gap before the 8-byte-aligned Link; no writer or reader observed. */
    struct Link link; /* 24-byte Link (vfTable, node, id). Sound_Constructor stores LinkVFTABLE and calls SetLink(link, nullptr); playSFXSound? calls SetLink(link, owner); Sound_CommitChannelPosition passes link.node (+0x70) to Camera_CenterOnPlayerFleet as the positional object; Sound_Destructor calls Link_UnlinkFromNode(link). */
    byte noOwner; /* playSFXSound? 0x1402e30e0 stores (owner == 0) here (byte store at record + 0x80). Sound_IsPlaying and Sound_Destructor consult it together with link.node. */
    undefined field11_0x81[7]; /* Alignment gap up to the 8-byte-aligned +0x88 pointer; no writer or reader observed. */
    float *fadeVolume; /* Nullable caller-owned volume multiplier. playSFXSound? stores its 6th argument; Camera_CenterOnPlayerFleet multiplies the computed volume by *p when non-null (12th argument); Sound_IsPlaying treats a negative value as 'no longer playing'; Sound_Destructor writes -1.0f through it when the record has an owner link or noOwner is set. */
    float *pitchScale; /* Nullable caller-owned multiplier for the pitch output (playSFXSound?'s 7th argument, Camera_CenterOnPlayerFleet's 13th argument, applied as *pitch *= *p). Not touched by the destructor and not read anywhere else in this batch. */
    byte field0x98; /* playSFXSound?'s 8th argument is also forwarded to the HGE play slot. Only reader: Sound_IsPlaying, which returns 'not playing' when it is set and the record has neither an owner link nor noOwner; when the record has one of those, a set value additionally requires fadeVolume's target to be >= 0. Its meaning is not established, so the name stays positional. */
    undefined field15_0x99[3]; /* Alignment gap between the byte at +0x98 and the int at +0x9c; no writer or reader observed. */
    int falloffBand; /* Camera_CenterOnPlayerFleet's 8th argument selects one of three constant sets for the distance falloff (values 0, 1, 2 shown; anything else skips the falloff). playSFXSound?'s 9th argument; Sound_Constructor zeroes it. */
    byte field0xa0; /* Camera_CenterOnPlayerFleet's 10th argument. It only matters when the record has no owner link: with a null owner the function returns early unless this byte is set, i.e. it forces the pan/positional pass without an owner. playSFXSound?'s 10th argument. */
    byte persistent; /* Sound_CompactAudioChannelArrays 0x1402e4c00 destroys every record when asked to (param_1 != 0) except those whose byte at +0xa1 is set. playSFXSound?'s 11th argument. */
    byte field0xa2; /* Only write is playSFXSound?'s 13th argument and the constructor's zero; no reader found in this batch, so the name stays positional. */
    undefined field20_0xa3[1]; /* Alignment gap before the 4-byte-aligned floats at +0xa4. */
    float effVolume; /* Distance-attenuated volume produced by Camera_CenterOnPlayerFleet (its 1st out argument) and pushed to the HGE channel slot +0x1e0 by Sound_CommitChannelPosition; read by playSFXSound?'s eviction loop to pick the quietest slot. */
    float effPitch; /* coreTimeWrap_ * pitch, produced by Camera_CenterOnPlayerFleet (3rd out argument) and pushed to the HGE channel slot +0x1e8. */
    float effPan; /* Owner screen-offset pan produced by Camera_CenterOnPlayerFleet (2nd out argument) and pushed to the HGE channel slot +0x1d8. */
};

typedef struct RenderTarget RenderTarget, *PRenderTarget;

typedef struct TextureSingle TextureSingle, *PTextureSingle;

struct TextureSingle { /* Highfleet 1.163 single-texture wrapper (.?AVTextureSingle@@, RTTI descriptor 0x1403c3788), 88 bytes (0x58). Size from two independent sites: TextureSingle_CreateFromMemory 0x1400852b0 does New(0x58) and RenderTarget_Create 0x1400839d0 reuses the same field block for its 0x60 object before installing the derived table; TextureSingle_ScalarDeletingDestructor 0x140082d40 then deletes with MOV EDX,0x58. Base is Texture (vtable 0x140356718, RTTI .?AVTexture@@): both the ctor and the destructor install that table after releasing the derived members, and Texture contributes only the vptr, so it is not nested (same exception as Effect). The member block is a D3D11 texture handle, an embedded D3D11_TEXTURE2D_DESC copy and the shader-resource view. */
    undefined vfTable[8]; /* The Texture vtable 0x140356740 is installed by TextureSingle_CreateFromMemory 0x1400852b0 and RenderTarget_Create 0x1400839d0; TextureSingle_ScalarDeletingDestructor 0x140082d40 restores the base table 0x140356718 (RTTI .?AVTexture@@) just before deleting. No TextureSingleVFTABLE composite exists and the base is a bare vptr, so the slot stays raw. */
    void *field1_0x8; /* Same pointer as +0x18 but never released - TextureSingle_ScalarDeletingDestructor 0x140082d40 releases only +0x50 and +0x18 - so this is the non-owning alias of the texture and +0x18 owns the reference. Both are written with the created ID3D11 texture in TextureSingle_CreateFromMemory 0x1400852b0 and RenderTarget_Create 0x1400839d0. Referent type not recoverable from the binary (no D3D11 datatype is loaded in this program). */
    int field2_0x10; /* Initialised to 0 by both creation sites and never read; RenderTarget_Create 0x1400839d0 writes the same 0. hypothesis: a refcount or state word. */
    undefined field3_0x14[4]; /* Padding before the owned texture pointer. */
    void *field4_0x18; /* The owned texture reference: the value created by CreateTexture2D / D3DX11CreateTextureFromMemory and released through vtable slot +0x10 by TextureSingle_ScalarDeletingDestructor 0x140082d40. */
    int width; /* First dword of the embedded D3D11_TEXTURE2D_DESC (D3D's first field is Width) and vtable slot 1, TextureSingle_GetField20 0x140083e70, which returns (float)*(uint*)(this+0x20); HGE's texture width/height adapters forward to these two slots, but which of the two is width is not provable from the binary - D3D's field order is the reason for the name. */
    int height; /* Second dword of the descriptor and vtable slot 2, TextureSingle_GetField24 0x140083d50 ((float)*(uint*)(this+0x24)); same width/height ambiguity as +0x20. */
    undefined field7_0x28[36]; /* Rest of the copied 0x2c-byte D3D11_TEXTURE2D_DESC (MipLevels, ArraySize, Format, SampleDesc, Usage, BindFlags, CPUAccessFlags, MiscFlags). The copy is proven - TextureSingle_CreateFromMemory 0x1400852b0 calls texture vtable +0x50 (GetDesc) into a 0x2c-byte local and moves five qwords plus one dword into this+0x20 - but no field of it is read by name in code, so it stays raw. */
    undefined field8_0x4c[4]; /* Tail padding of the descriptor block up to the view pointer (the descriptor ends at 0x4c). */
    void *shaderResourceView; /* The ID3D11ShaderResourceView created by device vtable +0x38 in both TextureSingle_CreateFromMemory 0x1400852b0 and RenderTarget_Create 0x1400839d0; released first through vtable slot +0x10 by TextureSingle_ScalarDeletingDestructor 0x140082d40. */
};

struct RenderTarget { /* Highfleet 1.163 render-target texture (.?AVRenderTarget@@, descriptor 0x1403c3978), 96 bytes (0x60). Size from RenderTarget_Create 0x1400839d0 (New(0x60)) and from RenderTarget_ScalarDeletingDestructor 0x140082c90, whose delete stub has MOV EDX,0x60. Parent is TextureSingle: the creator allocates the 0x60 object, fills the TextureSingle field block, installs the TextureSingle table 0x140356740 and only then overwrites slot 0 with the RenderTarget table 0x140356768; the destructor walks the same chain backwards (RenderTarget table, release +0x58; TextureSingle table, release +0x50 and +0x18; Texture table). The class adds exactly one member: the render-target view. */
    struct TextureSingle base; /* Inherited prefix, 88 = 0x58, proven by the create/destroy vtable chain described in the struct comment: RenderTarget_Create 0x1400839d0 stores PTR_TextureSingle_ScalarDeletingDestructor_140356740 and then PTR_RenderTarget_ScalarDeletingDestructor_140356768 over the same object, and RenderTarget_ScalarDeletingDestructor 0x140082c90 releases +0x58, restores the TextureSingle table and releases the base's +0x50 and +0x18. */
    void *renderTargetView; /* The ID3D11RenderTargetView returned by device vtable +0x48 in RenderTarget_Create 0x1400839d0; released first, through its own vtable slot +0x10, by RenderTarget_ScalarDeletingDestructor 0x140082c90. It is what makes a TextureSingle a render target. */
};

typedef struct TextureArray TextureArray, *PTextureArray;

struct TextureArray { /* Highfleet 1.163 texture-array adapter (.?AVTextureArray@@, descriptor 0x1403c5398), 40 bytes (0x28). Size from the only allocation site, Texture_LoadAllFromFolder 0x140170e30, which stores one New(0x28) per loaded texture into the caller's stride-0x28 array and writes fields up to +0x24. Base is Texture: the object's table 0x140366628 has Texture's scalar-deleting destructor 0x1401701e0 as slot 0, which restores the Texture table 0x140356718 (RTTI .?AVTexture@@) before freeing. Slots 1 and 2 of that table both return the constant 4096.0f (TextureArray_GetFixedDimension 0x140170b80), i.e. the adapter reports a fixed atlas dimension. */
    undefined vfTable[8]; /* Table 0x140366628: slot 0 = Texture_ScalarDeletingDtor 0x1401701e0 (installs the Texture base table 0x140356718), slots 1 and 2 = the fixed 4096.0f dimension getters. A vptr-only Texture base is not nested, so the slot stays raw. */
    void *field1_0x8; /* Array base pointer; holds the same value as +0x18. Texture_LoadAllFromFolder 0x140170e30 stores the media record's +0x58 array base here and then writes the last loaded texture's +0x50 value into that array at [this+0x24]. */
    int field2_0x10; /* Written as 1 by Texture_LoadAllFromFolder 0x140170e30 and never read. hypothesis: an element size or a flag. */
    undefined field3_0x14[4]; /* Padding before the second array pointer. */
    void *field4_0x18; /* Same pointer as +0x08; no destructor releases either, so the adapter only borrows the arrays it describes. */
    int count; /* Element count of the described arrays: Texture_LoadAllFromFolder 0x140170e30 computes (record[0xf] - record[0xe]) >> 3. */
    int index; /* Index of this element inside those arrays; Texture_LoadAllFromFolder 0x140170e30 stores the atoi'd file-name suffix here after decrementing it. */
};

typedef struct AADefence AADefence, *PAADefence;

struct AADefence { /* Highfleet 1.163 AADefence (ground anti-air defence site; the binary spells its RTTI ".?AVAADefence@@", the vtable label AADefenseVFTABLE, class code 0x80000000007 = Node's 7 plus class bits). 416 bytes (0x1A0) proven by its only allocation site, spawnGroundDefense 0x1402db030 (`New(0x1a0)` immediately followed by createGroundDefenseCreatures__ 0x140004e70). Parent proven by that constructor's first call, Node::Node. Members 0x128..0x1A0 come from that constructor, whose default stores and SetLink calls cover every byte; the class registers no serialized members (vtable 0x140352320 slot 7 = 0x1401924e0, the shared no-op AddProperty). */
    struct Node base; /* Inherited prefix: parent is Node (296 = 0x128). ) occupies offset zero; this class installs its own vtable over the inherited one after running the parent constructor. */
    float field1_0x128; /* Default 30.0f: createGroundDefenseCreatures__ stores 0x41F00000 here (@0x140004ecb). No reader or name found; the value looks like a range or timer on the spawned creature. */
    int field2_0x12c; /* HGE resource handle returned by HGE vtable +0x110 (HGE, 0, DAT_1403524dc) @0x140004ed8 - the same texture/sprite handle idiom the render classes use. Stored as a 4-byte int, not a pointer. */
    struct Link runnerLink; /* Embedded Link (LinkVFTABLE installed at 0x130 by createGroundDefenseCreatures__, node/id zeroed). Bound with SetLink @0x140004ef0 to the creature returned by the "Runner" factory; the spawned defence's creature is then created from this link's node at 0x138. Name is a hypothesis taken from that string. */
    struct CVec<Link> wheels; /* CVec<Link> (0x18 stride proven by the LinkVec_EmplaceReallocate / Link_CopyConstructor branch and the +0x18 end-pointer bump inside createGroundDefenseCreatures__): the constructor pushes one Link per wheel part, selected by comparing each part's name with "MDL_WHEEL_01". Capacity at 0x158. */
    struct Link field5_0x160; /* Embedded Link (LinkVFTABLE at 0x160, node/id zeroed). Never SetLink'd by the constructor and not touched by the deleting destructor beyond freeing it, so neither its role nor a name is known. */
    byte field6_0x178; /* Set to (xPosition < 0.0) by the constructor (@0x140004ee4), i.e. a raw flag recording that the site was spawned on the negative-x side. Not a serialized field and no reader was followed, so it is left unnamed. */
    undefined field7_0x179[7]; /* Untouched: the only write above the flag byte is the LinkVFTABLE install at 0x180. Padding before the 8-aligned Link. */
    struct Link field8_0x180; /* Embedded Link (LinkVFTABLE at 0x180, node/id zeroed). Bound with SetLink to the creature the constructor spawned and configured (ammo slots, state 2, speed -1.0f); the deleting destructor acts on it. Role is clear, but the game gives it no name - left unnamed rather than inventing one. */
    int field9_0x198; /* Set to 1 as the constructor's last write (@0x140004f4d): a state or initialised flag. Nothing reads it in the decompiled AA path, so it stays unnamed. */
    float xPosition; /* The constructor's second argument (xPosition) stored verbatim (@0x140004ef7) - the spawn position on the map axis. Name taken from the parameter it mirrors. */
};

typedef struct Ammo Ammo, *PAmmo;

struct Ammo {
    int reticle;
    undefined4 field1_0x4;
    struct EscadraName item_name;
    struct EscadraName shell_kind;
    struct EscadraName shell_kind2;
    struct EscadraName milimeterage;
    struct EscadraName magazine_image;
    struct EscadraName sign_ammo;
    float bullet_height;
    undefined4 dwPadding_cch;
    struct EscadraName shell_in;
    struct EscadraName shell_out;
    struct EscadraName shell_enemy;
    struct EscadraName shell_far;
    int nProjectile_logic_id;
    int nCaliber_index;
    float speed;
    float ap_drag;
    float explosive_power;
    float penetrative_power;
    float incendiary_power;
    float ttl;
    int shop_price;
    float shop_rarity;
    float shop_ammount;
    float fire_delay;
    int nSalvo_size;
    float aircraftStrengthContribution; /* Used as a per-ammo contribution by the map-aircraft weapon-strength aggregator.
For supported carried categories, count scaling depends on the reticle branch.
Descriptive analytical name; other uses and original serialized property name
have not been exhaustively established. Not proven to be mass or cargo weight. */
};

typedef struct Anistate Anistate, *PAnistate;

struct Anistate { /* Highfleet 1.163 Anistate: one animation state of a Sprite/NPC (class name "Anistate", class code 0x4000000003, RTTI .?AVAnistate@@). 176 bytes (0xb0) proven by DynNewSerializable 0x1402024e0, which handles code 0x4000000003 with New(0xb0) followed by the inline Anistate constructor; Anistate_ScalarDeletingDtor 0x1401a82c0 runs the destructor 0x1402ddda0 and frees. Members are proven by the serializer (vtable 0x140369400 slot 2 = 0x1402de990) and the deserializer (slot 3 = 0x1402de300), which name six keys; the constructor/copy-constructor (0x1402dfbe0 / 0x1402dd900) fix the storage. */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). Every class in this bundle is a direct ISerializable child and installs an 8-slot vtable (0 dtor pair, 2/3 shared generic serialize/deserialize over the Property list, 4 ISerializable::SerializeHeader 0x140192950, 5 ISerializable_SetProperty 0x1401922b0, 6 AlwaysReturn1 0x1400055d0, 7 class-specific AddProperty). A Node-derived class would carry a 296-byte Node prefix and a 44-slot table instead. */
    struct EscadraName m_name; /* serialized as m_name (serializer 0x1402de990 writes key 0x140371938 "m_name=" from this+0x48, length at +0x58). Cleared by the default constructor 0x1402dfbe0; copied by the copy constructor 0x1402dd900 (CopyString from +0x48). */
    struct EscadraName m_animation; /* serialized as m_animation (serializer 0x1402de990 writes key 0x140376340 "m_animation=" from this+0x68, length at +0x78). Cleared by the default constructor and copied by the copy constructor. Caveat: the deserializer 0x1402de300 feeds BOTH the "m_name" and the "m_animation" values into this+0x48, so a save round-trip loses m_animation; that looks like a copy-paste bug in the game, not a layout difference (the serializer proves the two strings are distinct). */
    float m_delay; /* serialized as m_delay (serializer 0x1402de990: MOVSS from this+0x88). Deserializer 0x1402de300 does atof -> MOVSS [this+0x88]. */
    undefined field4_0x8c[4]; /* Not read or written by the constructor, copy constructor, serializer or deserializer: genuine hole between m_delay and m_mode. */
    int m_mode; /* serialized as m_mode (serializer 0x1402de990: MOV EDX,[this+0x90], integer overload; deserializer 0x1402de300 does atoi -> [this+0x90]). Zeroed by the default constructor. */
    float m_speed; /* serialized as m_speed (serializer 0x1402de990: MOVSS from this+0x94). Copied by the copy constructor 0x1402dd900 (4-byte copy from +0x94). Distinct from m_mode: m_mode is an int at 0x90, m_speed a float at 0x94. */
    undefined field7_0x98[24]; /* serialized as m_links.size: an embedded 24-byte vector (begin this+0x98, end this+0xa0, capacity this+0xa8; the serializer computes the count as (end-begin)>>3 and the copy constructor reallocates through vec_realloc_insert). Element is an 8-byte record {int at +0, float at +4} (deserializer builds CONCAT44(float, int)), i.e. a link/keyframe pair; Ghidra has no CVec variant for an 8-byte pair, so the storage stays undefined rather than inventing an element type. */
};

typedef struct astruct astruct, *Pastruct;

struct astruct {
    int field0_0x0;
    int padding?;
    undefined field2_0x8;
    undefined field3_0x9;
    undefined field4_0xa;
    undefined field5_0xb;
    undefined field6_0xc;
    undefined field7_0xd;
    undefined field8_0xe;
    undefined field9_0xf;
    undefined field10_0x10;
    undefined field11_0x11;
    undefined field12_0x12;
    undefined field13_0x13;
    undefined field14_0x14;
    undefined field15_0x15;
    undefined field16_0x16;
    undefined field17_0x17;
    undefined8 field18_0x18;
    undefined8 field19_0x20;
    undefined field20_0x28;
    undefined field21_0x29;
    undefined field22_0x2a;
    undefined field23_0x2b;
    undefined field24_0x2c;
    undefined field25_0x2d;
    undefined field26_0x2e;
    undefined field27_0x2f;
    undefined field28_0x30;
    undefined field29_0x31;
    undefined field30_0x32;
    undefined field31_0x33;
    undefined field32_0x34;
    undefined field33_0x35;
    undefined field34_0x36;
    undefined field35_0x37;
    undefined8 field36_0x38;
    undefined8 field37_0x40;
    undefined field38_0x48;
    undefined field39_0x49;
    undefined field40_0x4a;
    undefined field41_0x4b;
    undefined field42_0x4c;
    undefined field43_0x4d;
    undefined field44_0x4e;
    undefined field45_0x4f;
    undefined field46_0x50;
    undefined field47_0x51;
    undefined field48_0x52;
    undefined field49_0x53;
    undefined field50_0x54;
    undefined field51_0x55;
    undefined field52_0x56;
    undefined field53_0x57;
    undefined8 field54_0x58;
    undefined8 field55_0x60;
    undefined field56_0x68;
    undefined field57_0x69;
    undefined field58_0x6a;
    undefined field59_0x6b;
    undefined field60_0x6c;
    undefined field61_0x6d;
    undefined field62_0x6e;
    undefined field63_0x6f;
    undefined field64_0x70;
    undefined field65_0x71;
    undefined field66_0x72;
    undefined field67_0x73;
    undefined field68_0x74;
    undefined field69_0x75;
    undefined field70_0x76;
    undefined field71_0x77;
    undefined8 field72_0x78;
    undefined8 field73_0x80;
    undefined field74_0x88;
    undefined field75_0x89;
    undefined field76_0x8a;
    undefined field77_0x8b;
    undefined field78_0x8c;
    undefined field79_0x8d;
    undefined field80_0x8e;
    undefined field81_0x8f;
    undefined field82_0x90;
    undefined field83_0x91;
    undefined field84_0x92;
    undefined field85_0x93;
    undefined field86_0x94;
    undefined field87_0x95;
    undefined field88_0x96;
    undefined field89_0x97;
    undefined8 field90_0x98;
    undefined8 field91_0xa0;
    undefined field92_0xa8;
    undefined field93_0xa9;
    undefined field94_0xaa;
    undefined field95_0xab;
    undefined field96_0xac;
    undefined field97_0xad;
    undefined field98_0xae;
    undefined field99_0xaf;
    undefined field100_0xb0;
    undefined field101_0xb1;
    undefined field102_0xb2;
    undefined field103_0xb3;
    undefined field104_0xb4;
    undefined field105_0xb5;
    undefined field106_0xb6;
    undefined field107_0xb7;
    undefined8 field108_0xb8;
    undefined8 field109_0xc0;
    float field110_0xc8;
    undefined field111_0xcc;
    undefined field112_0xcd;
    undefined field113_0xce;
    undefined field114_0xcf;
    undefined field115_0xd0;
    undefined field116_0xd1;
    undefined field117_0xd2;
    undefined field118_0xd3;
    undefined field119_0xd4;
    undefined field120_0xd5;
    undefined field121_0xd6;
    undefined field122_0xd7;
    undefined field123_0xd8;
    undefined field124_0xd9;
    undefined field125_0xda;
    undefined field126_0xdb;
    undefined field127_0xdc;
    undefined field128_0xdd;
    undefined field129_0xde;
    undefined field130_0xdf;
    undefined8 field131_0xe0;
    undefined8 field132_0xe8;
    undefined field133_0xf0;
    undefined field134_0xf1;
    undefined field135_0xf2;
    undefined field136_0xf3;
    undefined field137_0xf4;
    undefined field138_0xf5;
    undefined field139_0xf6;
    undefined field140_0xf7;
    undefined field141_0xf8;
    undefined field142_0xf9;
    undefined field143_0xfa;
    undefined field144_0xfb;
    undefined field145_0xfc;
    undefined field146_0xfd;
    undefined field147_0xfe;
    undefined field148_0xff;
    undefined8 field149_0x100;
    undefined8 field150_0x108;
    undefined field151_0x110;
    undefined field152_0x111;
    undefined field153_0x112;
    undefined field154_0x113;
    undefined field155_0x114;
    undefined field156_0x115;
    undefined field157_0x116;
    undefined field158_0x117;
    undefined field159_0x118;
    undefined field160_0x119;
    undefined field161_0x11a;
    undefined field162_0x11b;
    undefined field163_0x11c;
    undefined field164_0x11d;
    undefined field165_0x11e;
    undefined field166_0x11f;
    undefined8 field167_0x120;
    undefined8 field168_0x128;
    undefined field169_0x130;
    undefined field170_0x131;
    undefined field171_0x132;
    undefined field172_0x133;
    undefined field173_0x134;
    undefined field174_0x135;
    undefined field175_0x136;
    undefined field176_0x137;
    undefined field177_0x138;
    undefined field178_0x139;
    undefined field179_0x13a;
    undefined field180_0x13b;
    undefined field181_0x13c;
    undefined field182_0x13d;
    undefined field183_0x13e;
    undefined field184_0x13f;
    undefined8 field185_0x140;
    undefined8 field186_0x148;
    undefined field187_0x150;
    undefined field188_0x151;
    undefined field189_0x152;
    undefined field190_0x153;
    undefined field191_0x154;
    undefined field192_0x155;
    undefined field193_0x156;
    undefined field194_0x157;
    float field195_0x158;
    undefined field196_0x15c;
    undefined field197_0x15d;
    undefined field198_0x15e;
    undefined field199_0x15f;
    float field200_0x160;
    undefined field201_0x164;
    undefined field202_0x165;
    undefined field203_0x166;
    undefined field204_0x167;
    undefined field205_0x168;
    undefined field206_0x169;
    undefined field207_0x16a;
    undefined field208_0x16b;
    float field209_0x16c;
    undefined field210_0x170;
    undefined field211_0x171;
    undefined field212_0x172;
    undefined field213_0x173;
    undefined field214_0x174;
    undefined field215_0x175;
    undefined field216_0x176;
    undefined field217_0x177;
    undefined field218_0x178;
    undefined field219_0x179;
    undefined field220_0x17a;
    undefined field221_0x17b;
    undefined field222_0x17c;
    undefined field223_0x17d;
    undefined field224_0x17e;
    undefined field225_0x17f;
    undefined field226_0x180;
    undefined field227_0x181;
    undefined field228_0x182;
    undefined field229_0x183;
    undefined field230_0x184;
    undefined field231_0x185;
    undefined field232_0x186;
    undefined field233_0x187;
};

typedef struct Frame Frame, *PFrame;

struct Frame { /* Highfleet 1.163 Frame (Body-derived ship frame record, classname string "Frame", class code 0x1F, vtable 0x140360670 = PTR_Frame_ScalarDeletingDestructor_140360670). 2648 bytes (0xA58) = Body 0xA40 + 0x18, proven by DynNewSerializable 0x1402024e0 (`New(0xa58)` for code 0x1F, then Frame_Constructor 0x14011bce0). Parent proven by that constructor's first call, Body::Body_Constructor 0x140015ed0. Size, parent and shape only: the class registers no properties (vtable slot 7 = 0x140005E70, a shared no-op), so all 24 own bytes are an evidence-annotated hole. */
    struct Body base; /* Inherited prefix: parent is Body (2624 = 0xA40). ) occupies offset zero; this class installs its own vtable over the inherited one after running the parent constructor. */
    undefined field1_0xa40[24]; /* The three qwords at 0xA40/0xA48/0xA50 are zeroed back to back by Frame_Constructor 0x14011bce0 (param_1[0x148..0x14a] = 0) and nothing after construction writes them again in any decompiled Frame function (Frame_BuildLinkList 0x1400458c0, Frame_IsStatic 0x14011caa0, Frame_RecomputeBounds 0x14011cf60, Frame_Reflect 0x14011cbc0, Frame_RemoveBody 0x14011cc60 never reference 0xA40..0xA58). Three consecutive zeroed qwords match one empty 24-byte container (CVec/vector) or three unset pointers; neither element type nor name is proven. */
};

typedef struct GuiBinding GuiBinding, *PGuiBinding;

struct GuiBinding { /* Highfleet 1.163 GuiBinding (GUI-derived binding of a widget to an input/slot id, classname string "GuiBinding", class code 0x200000004000F, vtable 0x140362E60). 3728 bytes (0xE90) = GUI 0xE70 + 0x20, proven by the only allocation site: setPlayerControls 0x1401d5ce0 does `New(0xE90)` and immediately calls GuiBinding_Constructor 0x14012abf0 (the class is not in the DynNewSerializable switch). Registers no properties (vtable slot 7 = 0x140005E70 no-op). */
    struct GUI base; /* Inherited prefix: parent is GUI (3696 = 0xE70), whose own members end exactly where this class's start. The constructors run GUI::GUI_2 0x14012a910 first and only then overwrite *this with the class vtable, so the vptr lives inside base (base.base.base.vfTable, typed ISerializableVFTABLE *). The table is the 16-slot GUI shape (slot 0 dtor, 1 guard, 2/3 generic serialize/deserialize, 4 Body::SerializeHeader 0x14004f010, 5 0x140025240, 6 shared initialize 0x1401636b0, 7 class AddProperty), not the 8-slot ISerializable one. */
    undefined field1_0xe70[24]; /* 24-byte container triple zeroed by GuiBinding_Constructor (begin 0xE70, end 0xE78, capacity 0xE80) and grown by vec_realloc_insert 0x1400 with 8-byte elements: the constructor appends its bound-widget pointer argument (param_2) here. Left untyped because no CVec<T> exists for a GUI/ISerializable pointer vector; CVec<ISerializable> would be byte-compatible but claims an element type this code never states. */
    int bindId; /* 4-byte binding id stored by GuiBinding_Constructor from its third argument (*(undefined4 *)(param_1 + 0x1d1) = param_3). No serializer, so the name is a hypothesis taken from the constructor's role; the field is an id, not a count (it is never incremented). */
    undefined field3_0xe8c[4]; /* Trailing 4 bytes of the New(0xE90) allocation; the constructor's last write is the dword at 0xE88, and nothing else touches 0xE8C. */
};

typedef struct HistoryDesign HistoryDesign, *PHistoryDesign;

struct HistoryDesign { /* Highfleet 1.163 HistoryDesign (per-creature design snapshot, classname string "HistoryDesign", class code 0x100000000003, vtable 0x140354BB0 = HistoryDesignVFTABLE). 192 bytes (0xC0) proven by DynNewSerializable 0x1402024e0 (`New(0xc0)` for code 0x100000000003, then HistoryDesign_Constructor 0x14005e0d0) and independently by the allocation in HistoryDesign_CreateFromCreature 0x1402199e0 (`New(0xc0)`). Members 0x48..0xC0 come from the class's own AddProperty 0x140077840 (vtable slot 7, mislabelled "Property_RegisterMarkFields") cross-checked against the copy constructor 0x14005df60. */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). ) occupies offset zero; this class installs its own vtable over the inherited one after running the parent constructor. */
    struct Node *design; /* Serialized as the object property "design" (OProperty in 0x140077840, target this+0x48). It is an 8-byte object pointer: HistoryDesign_CreateFromCreature 0x1402199e0 builds a Node(Node::Node, name copied from the creature) and passes it in, and the copy constructor 0x14005df60 null-tests this+0x48 and deep-copies it with Creature_CloneSubtree. Ghidra shows the field as ISerializableVFTABLE * only because that copy constructor is typed against a non-existent second ISerializable at 0x48. */
    struct EscadraName designName; /* Serialized as "designName" (SProperty in 0x140077840; the registration copies through length this+0x60 and capacity this+0x68 - this EscadraName's standard 0x20 layout). Both constructors SSO-initialise it (length 0x60 = 0, capacity 0x68 = 0xF) and then CopyString the design name passed in. */
    double timeCreation; /* Serialized as "timeCreation" as a DProperty, i.e. an 8-byte double, by 0x140077840. The constructors store their third argument here with one 8-byte move; Ghidra types that move as EObjectCode because of the same fake second-ISerializable view - the width (8) agrees with the DProperty, the type does not. */
    struct Vec2 bounding; /* Serialized member-wise as "&bounding.x" and "&bounding.y" (two FProperties bound to this+0x78 and this+0x7C in 0x140077840). Copied as one 8-byte unit from the creature (HistoryDesign_CreateFromCreature passes creature+0x1848) and in the copy constructor. */
    float m_msg_power; /* Serialized as m_msg_power (FProperty @0x140077840). Copied 4 bytes at a time from creature+0x1968 by HistoryDesign_Constructor 0x14005e0d0. */
    float m_msg_fuel; /* Serialized as m_msg_fuel (FProperty @0x140077840). Copied from creature+0x196C. */
    float m_msg_dynamic; /* Serialized as m_msg_dynamic (FProperty @0x140077840). The constructors copy creature+0x1974 into this dword as four separate byte moves, which is why Ghidra renders them as bool/serializationGate writes. */
    int m_init_parts; /* Serialized as m_init_parts (IProperty @0x140077840). Copied from creature+0x1980. */
    int m_init_parts_integral; /* Serialized as m_init_parts_integral (IProperty @0x140077840). Copied from creature+0x1984. */
    int m_init_parts_expendables; /* Serialized as m_init_parts_expendables (IProperty @0x140077840). Copied from creature+0x1988. */
    float m_init_hp; /* Serialized as m_init_hp (FProperty @0x140077840). Copied from creature+0x198C. */
    float m_init_hp_integral; /* Serialized as m_init_hp_integral (FProperty @0x140077840). Copied from creature+0x1990. */
    float m_init_fuel; /* Serialized as m_init_fuel (FProperty @0x140077840). Copied from creature+0x1994. */
    float m_init_power; /* Serialized as m_init_power (FProperty @0x140077840; note the registration order differs from the address order - price is registered before power). Copied from creature+0x1998. */
    float m_init_price; /* Serialized as m_init_price (FProperty @0x140077840). Copied from creature+0x199C. */
    float m_init_dynamic; /* Serialized as m_init_dynamic (FProperty @0x140077840). Copied from creature+0x19A0. */
    int m_init_nukes; /* Serialized as m_init_nukes (IProperty @0x140077840). Copied from creature+0x19A4. */
    int m_init_crafts; /* Serialized as m_init_crafts (IProperty @0x140077840). Copied from creature+0x19A8. */
    int m_init_missiles; /* Serialized as m_init_missiles (IProperty @0x140077840, the last registration). Copied from creature+0x19AC. */
    undefined field20_0xbc[4]; /* Uncovered tail of the New(0xC0) allocation: HistoryDesign_InitBaseFields 0x140073180 only zeroes the dword at 0xB8 and nothing reads 0xBC. */
};

typedef struct Keybind Keybind, *PKeybind;

struct Keybind { /* Highfleet 1.163 Keybind: one key binding entry (class name "Keybind", class code 0x2000000003 = CODE_KEYBIND). 80 bytes (0x50) proven by DynNewSerializable 0x1402024e0: code 0x2000000003 -> New(0x50) + an inline constructor that sets vtable 0x140369448, CopyString "Keybind" and both properties; the same registration body is saved as Keybind_Constructor 0x14023f970 (really vtable slot 7, AddProperty). */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). Every class in this bundle is a direct ISerializable child and installs an 8-slot vtable (0 dtor pair, 2/3 shared generic serialize/deserialize over the Property list, 4 ISerializable::SerializeHeader 0x140192950, 5 ISerializable_SetProperty 0x1401922b0, 6 AlwaysReturn1 0x1400055d0, 7 class-specific AddProperty). A Node-derived class would carry a 296-byte Node prefix and a 44-slot table instead. */
    int m_keycode; /* serialized as m_keycode (IProperty bound to this+0x48 by Keybind_Constructor 0x14023f970 and by the inline constructor in DynNewSerializable 0x1402024e0). */
    int m_itemcode; /* serialized as m_itemcode (IProperty bound to this+0x4c). Keybind: m_keycode is the virtual key, m_itemcode the command id the key maps to. */
};

typedef struct List List, *PList;

struct List { /* Highfleet 1.163 List (GUI-derived scrollable list widget, classname string "List", class code 0x24000F, vtable 0x140361990). 3824 bytes (0xEF0) = GUI 0xE70 + 0x80, proven by DynNewSerializable 0x1402024e0 (`New(0xef0)` for code 0x24000F, then List_Constructor 0x14012b000). The class registers no properties of its own (vtable slot 7 = 0x140005E70, a shared no-op), so the members come from the item/flush/scroll code: List_AddItem 0x14015c540, List_GetItemAt 0x14015f8e0 and List_BuildScrollList 0x14016a5c0. */
    struct GUI base; /* Inherited prefix: parent is GUI (3696 = 0xE70), whose own members end exactly where this class's start. The constructors run GUI::GUI_2 0x14012a910 first and only then overwrite *this with the class vtable, so the vptr lives inside base (base.base.base.vfTable, typed ISerializableVFTABLE *). The table is the 16-slot GUI shape (slot 0 dtor, 1 guard, 2/3 generic serialize/deserialize, 4 Body::SerializeHeader 0x14004f010, 5 0x140025240, 6 shared initialize 0x1401636b0, 7 class AddProperty), not the 8-slot ISerializable one. */
    struct CVec<EscadraName> items; /* CVec<EscadraName>, 0x20-byte element stride proven by List_AddItem 0x14015c540: it copies the item name into *(this+0xE78) and advances by 0x20 (CopyEscadraName 0x140056080). Name is a hypothesis (no serializer key); the triple begin/end/capacityEnd at 0xE70/0xE78/0xE80 is proven by the grow path. List_Constructor zeroes all three. */
    struct CVec<Link> itemLinks; /* CVec<Link> (0x18 stride): List_AddItem pushes Link_ConstructFromBody(body) here and List_GetItemAt returns *(this+0xE88)[index].node (the element's +8 field), i.e. one bound object per row. Capacity at 0xE98. Name is a hypothesis. */
    struct CVec<Link> rowLinks; /* CVec<Link> (0x18 stride): List_BuildScrollList 0x14016a5c0 pushes one Link per created GL_LIST_BUTTON widget into this vector (LinkVec_EmplaceReallocate at this+0xEA0) and List_AddItem compares its length with items to compute the scroll remainder. Capacity at 0xEB0. Name is a hypothesis. */
    struct CVec<Link> containerLinks; /* CVec<Link> (0x18 stride): List_BuildScrollList pushes one Link per created GL_LIST_MINI row container into this vector (LinkVec_EmplaceReallocate at this+0xEB8). Capacity at 0xEC8. Name is a hypothesis. */
    struct Link slider; /* Embedded Link (List_Constructor installs LinkVFTABLE at 0xED0 and zeroes node/id). List_BuildScrollList ends with SetLink(0x140194de0)(this+0xED0, slider), binding the Slider it created; List_AddItem then reaches the slider through this link's node at 0xED8 and writes its m_max (GUI+0xA88) and m_overmax (Slider+0xE74). Serialized as Link.id if at all - no registration exists. */
    int currentRow; /* Current row index: List_GetItemAt 0x14015f8e0 substitutes this value when called with a negative index. Zeroed by List_Constructor (@0x14012b0a8). Name is a hypothesis (no key). */
    undefined field7_0xeec[4]; /* Last 4 bytes of the New(0xEF0) allocation; no writer or reader found. */
};

typedef struct MapDecal MapDecal, *PMapDecal;

struct MapDecal { /* Highfleet 1.163 MapDecal: a decorative sprite placed on the campaign map (class name "MapDecal", class code 0x40000000003 = CODE_MAPDECAL). 88 bytes (0x58) proven by DynNewSerializable 0x1402024e0: code 0x40000000003 -> New(0x58) + the inline constructor, which is also saved as MapDecal_Constructor 0x1401b11f0 (same New(0x58)). Its vtable is 0x140369790 (slot 0 = 0x1401a8400, slot 7 = 0x14023fa80 = PositionScale_RegisterProperties). */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). Every class in this bundle is a direct ISerializable child and installs an 8-slot vtable (0 dtor pair, 2/3 shared generic serialize/deserialize over the Property list, 4 ISerializable::SerializeHeader 0x140192950, 5 ISerializable_SetProperty 0x1401922b0, 6 AlwaysReturn1 0x1400055d0, 7 class-specific AddProperty). A Node-derived class would carry a 296-byte Node prefix and a 44-slot table instead. */
    struct Vec2 m_position; /* serialized as m_position.x / m_position.y (PositionScale_RegisterProperties 0x14023fa80 binds FProperties to +0x48 and +0x4c). The constructor 0x1401b11f0 stores the caller's 8-byte position argument into +0x48 as one qword. */
    float m_scale; /* serialized as m_scale (FProperty bound to +0x50 in 0x14023fa80); the constructor 0x1401b11f0 stores its second argument there. */
    undefined field3_0x54[4]; /* Not touched by the constructor, the property registration or any analysed reader: hole up to the 0x58 length. */
};

typedef struct MapShip MapShip, *PMapShip;

struct MapShip { /* Highfleet 1.163 MapShip: a ship shown on the campaign map (RTTI .?AVMapShip@Escadra@@, class name string "Escadra::MapShip", class code 0x10000000003). 160 bytes (0xa0) proven by DynNewSerializable 0x1402024e0: code 0x10000000003 -> New(0xa0) + EscadraMapShip_Constructor 0x1400e4580. Every member is a property registered by MapShipEscadra_AddProperty 0x140103830 (vtable 0x14035e498 slot 7), which binds pBody.id, pEscadra.id, pCreature.id, index, wing, curs and prevCurs - so the layout is complete with no holes. */
    struct ISerializable base; /* Inherited prefix: EscadraMapShip_Constructor 0x1400e4580 calls ISerializable::ISerializable and installs the 8-slot vtable 0x14035e498 (slot 0 = 0x1400e80d0, slot 7 = 0x140103830). */
    struct Link pBody; /* serialized as pBody.id: the Link at +0x48 whose id is +0x58 (MapShipEscadra_AddProperty 0x140103830 binds an I64Property to +0x58). LinkVFTABLE is installed at +0x48 by the constructor, which then SetLink(+0x48,NULL). */
    struct Link pEscadra; /* serialized as pEscadra.id: the Link at +0x60 whose id is +0x70 (I64Property in 0x140103830); the fleet this map ship belongs to. */
    struct Link pCreature; /* serialized as pCreature.id: the Link at +0x78 whose id is +0x88 (I64Property in 0x140103830); the Creature that owns the map ship. */
    int index; /* serialized as index (IProperty at +0x90 in 0x140103830); the ship's position inside its formation. */
    int wing; /* serialized as wing (IProperty at +0x94 in 0x140103830); cleared by EscadraMapShip_InitBaseFields 0x1400f8300. */
    float curs; /* serialized as curs (FProperty at +0x98 in 0x140103830); current course/heading. EscadraMapShip_InitBaseFields zeroes the pair. */
    float prevCurs; /* serialized as prevCurs (FProperty at +0x9c in 0x140103830); course of the previous frame, used for interpolation. */
};

typedef struct Mesh Mesh, *PMesh;

struct Mesh { /* Highfleet 1.163 Mesh: a vertex pair list (class name "Mesh", class code 0x40000003). 88 bytes (0x58) proven by DynNewSerializable 0x1402024e0: code 0x40000003 -> New(0x58) + Mesh 0x14027e9e0. The vtable it installs is 0x140372978 (8 ISerializable slots; slot 2 = Mesh_SerializeToStream 0x14027efe0, slot 3 = 0x14027eb50). Note the old label on slot 0 and on the constructor still says QwordList/PhysicsFixture - both are wrong for this address range. */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). Every class in this bundle is a direct ISerializable child and installs an 8-slot vtable (0 dtor pair, 2/3 shared generic serialize/deserialize over the Property list, 4 ISerializable::SerializeHeader 0x140192950, 5 ISerializable_SetProperty 0x1401922b0, 6 AlwaysReturn1 0x1400055d0, 7 class-specific AddProperty). A Node-derived class would carry a 296-byte Node prefix and a 44-slot table instead. */
    float *vertices; /* m_size'ed vertex array: Mesh_SerializeToStream 0x14027efe0 writes m_size as *(int *)(this+0x50) and then reads *(float *)(*(longlong *)(this+0x48) + n) / + 4 for n = 0..size-1, so this is a bare float pointer with an 8-byte (two float) stride, not a CVec. The constructor 0x14027e9e0 zeroes both halves of the pointer. */
    int m_size; /* serialized as m_size (mesh vertex count) by Mesh_SerializeToStream 0x14027efe0; zeroed by the constructor 0x14027e9e0. */
    undefined field3_0x54[4]; /* The constructor 0x14027e9e0 zeroes this dword but neither the serializer 0x14027efe0 nor any analysed reader touches it, so its meaning is unknown: hole, not invented padding. */
};

typedef struct ObjectList ObjectList, *PObjectList;

struct ObjectList { /* Highfleet 1.163 ObjectList: the inventory/object list widget (class name "ObjectList", class code 0x44000f). 3864 bytes (0xf18) proven by DynNewSerializable 0x1402024e0: code 0x44000f -> New(0xf18) + ObjectList::ObjectList 0x14012b0d0, which calls GUI::GUI_2 and starts writing at 0xe70. PARENT GUI, not Body: the class is a GUI child whose own 0xa8 bytes start exactly where GUI (3696 = 0xe70) ends. vtable 0x140361d08 (COL 0x14037e578). Only the shapes of the last 0xa8 bytes are proven (three embedded Links, an EscadraName and five scalars, all written by the constructor); no property registration or serializer override exists for them - slot 2/3/4 of the vtable are the inherited generic Body ones - so only the one Link with a proven reader is named. Treat this struct as a correct size plus an honest hole map. */
    struct GUI base; /* Inherited prefix: ObjectList::ObjectList 0x14012b0d0 calls GUI::GUI_2. GUI is 3696 = 0xe70, exactly where ObjectList's own members start, and the allocation 0xf18 = 0xe70 + 0xa8 confirms it. */
    undefined field1_0xe70[24]; /* Embedded Link: the constructor installs LinkVFTABLE at +0xe70, zeroes +0xe78/+0xe80 and calls SetLink(+0xe70,NULL). Not named because no reader identifies which of the widget's lists it threads. */
    struct Link linkedObject; /* The list's linked object: ObjectList_SetLinkedObject 0x14016bd10 is literally SetLink(this+0xe88, arg2) - a vtable override at +0x368 in the ObjectList table. The constructor installs LinkVFTABLE at +0xe88 and zeroes +0xe90/+0xe98. */
    undefined field3_0xea0[24]; /* Third embedded Link (LinkVFTABLE at +0xea0, SetLink(+0xea0,NULL), +0xea8/+0xeb0 zeroed). No reader identifies its role. */
    undefined field4_0xeb8[8]; /* Zeroed by the constructor 0x14012b0d0; no reader found. Hole. */
    undefined field5_0xec0[8]; /* Zeroed by the constructor 0x14012b0d0; no reader found. Hole. */
    undefined field6_0xec8[8]; /* Zeroed by the constructor 0x14012b0d0; no reader found. Hole. */
    undefined field7_0xed0[8]; /* Zeroed by the constructor 0x14012b0d0; no reader found. Hole. */
    undefined field8_0xed8[8]; /* Zeroed by the constructor 0x14012b0d0; no reader found. Hole. */
    undefined field9_0xee0[8]; /* Zeroed by the constructor 0x14012b0d0; no reader found. Hole. */
    undefined field10_0xee8[4]; /* Zeroed by the constructor 0x14012b0d0 (MOV dword [this+0xee8],0); no reader found. Hole. */
    byte field11_0xeec; /* Set to 1 by the constructor 0x14012b0d0 (MOV byte [this+0xeec],1); a flag, kept as a raw byte. No reader found. */
    undefined field12_0xeed[3]; /* Alignment padding between the flag byte at +0xeec and the EscadraName at +0xef0. */
    struct EscadraName field13_0xef0; /* EscadraName cleared by the constructor (CopyString target +0xef0, length +0xf00 = 0, capacity +0xf08 = 0xf); the caption/title of the list. Left unnamed because the key it is loaded from is not known. */
    undefined field14_0xf10[4]; /* Set to 1 by the constructor 0x14012b0d0 (MOV dword [this+0xf10],1); no reader found. Hole. */
    byte field15_0xf14; /* Set to 1 by the constructor 0x14012b0d0 (MOV byte [this+0xf14],1); a flag, raw byte. No reader found. */
    undefined field16_0xf15[3]; /* Tail padding up to the 0xf18 length; never touched. */
};

typedef struct Panel Panel, *PPanel;

struct Panel { /* Highfleet 1.163 Panel (GUI-derived frame/background widget, classname string "Panel", class code 0xC000F, vtable 0x140362098 = PanelVFTABLE). 3736 bytes (0xE98) = GUI 0xE70 + 0x28, proven by DynNewSerializable 0x1402024e0 (`New(0xe98)` for code 0xC000F, then Panel::Constructor 0x14012b230). Note: the label "Replica_AddProperties" on vtable slot 7 0x140165b80 is wrong - it is this class's AddProperty. */
    struct GUI base; /* Inherited prefix: parent is GUI (3696 = 0xE70), whose own members end exactly where this class's start. The constructors run GUI::GUI_2 0x14012a910 first and only then overwrite *this with the class vtable, so the vptr lives inside base (base.base.base.vfTable, typed ISerializableVFTABLE *). The table is the 16-slot GUI shape (slot 0 dtor, 1 guard, 2/3 generic serialize/deserialize, 4 Body::SerializeHeader 0x14004f010, 5 0x140025240, 6 shared initialize 0x1401636b0, 7 class AddProperty), not the 8-slot ISerializable one. */
    struct EscadraName m_backname_hat; /* Serialized as m_backname_hat (SProperty in the class's own AddProperty 0x140165b80, vtable 0x140362098 slot 7; the registration reads length this+0xE80 and capacity this+0xE88). Default "gui_std_hat" (Panel_InitDefaults 0x140161660 @0x1401616a5); Panel::Constructor 0x14012b230 SSO-initialises length 0xE80 = 0 and capacity 0xE88 = 0xF. */
    undefined field2_0xe90[8]; /* Zeroed as one qword by Panel_InitDefaults (@0x1401616bd: *(param_1+0xE90) = 0). No property registration covers it and no reader was found, so it is left as a hole. */
};

typedef struct PanelDesign PanelDesign, *PPanelDesign;

struct PanelDesign { /* Highfleet 1.163 PanelDesign - the game's own classname string is "MapCraft" (class code 0x800000001047, vtable 0x14035EB28 = PTR_MapCraft_ScalarDeletingDestructor_14035eb28). 832 bytes (0x340) proven by DynNewSerializable 0x1402024e0 (`New(0x340)` for code 0x800000001047, then PanelDesign_Constructor 0x1400e4530); 0x340 = Launched 0x2F0 + 0x50. Parent proven by that constructor's first call, Launched_Constructor, before it installs its own vtable. Members 0x2F0..0x340 come from the class's own AddProperty 0x140103230 (vtable slot 7). Recommendation: the symbol/struct name should probably become MapCraft - see the notes. */
    struct Launched base; /* Inherited prefix: parent is Launched (752 = 0x2F0). ) occupies offset zero; this class installs its own vtable over the inherited one after running the parent constructor. */
    float m_initAACombatValue; /* Serialized as m_initAACombatValue (FProperty @0x140103230, the class's own AddProperty). Zeroed by MapCraft_InitBaseFields 0x1400f8290 (@0x1400f82ba). */
    float m_initASCombatValue; /* Serialized as m_initASCombatValue (FProperty @0x140103230). Zeroed as part of the same qword store at 0x2F0. */
    float m_initGunsCombatValue; /* Serialized as m_initGunsCombatValue (FProperty @0x140103230). Zeroed by MapCraft_InitBaseFields (@0x1400f82c8). */
    float m_AACombatValue; /* Serialized as m_AACombatValue (FProperty @0x140103230). */
    float m_ASCombatValue; /* Serialized as m_ASCombatValue (FProperty @0x140103230). Zeroed as a dword by MapCraft_InitBaseFields (@0x1400f82d2). */
    float m_gunsCombatValue; /* Serialized as m_gunsCombatValue (FProperty @0x140103230). Zeroed as a qword by MapCraft_InitBaseFields (@0x1400f82ae), which also clears 0x2FC. */
    int targetPositionsCycle; /* Serialized as targetPositionsCycle (IProperty @0x140103230 - the only key in this class without an m_init/m_ combat prefix). */
    undefined field8_0x30c[4]; /* No property registration and no write by either constructor: alignment hole between the int at 0x308 and the 8-aligned vector at 0x310. */
    undefined field9_0x310[24]; /* Serialized as vecTargetPositions (VProperty @0x140103230, target this+0x310) and zeroed as three qwords by PanelDesign_Constructor 0x1400e4530 (qwords at 0x310/0x318/0x320): a 24-byte container triple. Left untyped because the element type is not proven - the position records would be Vec2 (8 bytes) but no CVec<Vec2> type exists and the vector is not touched by any decompiled MapCraft function. */
    byte isLowFuel; /* Serialized as isLowFuel (BProperty @0x140103230, byte at this+0x328). Zeroed as part of a 16-bit store by MapCraft_InitBaseFields (@0x1400f82a7). */
    byte isDirectManage; /* Serialized as isDirectManage (BProperty @0x140103230, byte at this+0x329). Cleared by the same 16-bit store as isLowFuel. */
    undefined field12_0x32a[2]; /* Not registered and not written; padding before the m_searchingCenterPoint Vec2 at 0x32C. */
    struct Vec2 m_searchingCenterPoint; /* Serialized member-wise as m_searchingCenterPoint.x and .y (two FProperties bound to this+0x32C and this+0x330 in 0x140103230). Both constructors zero the qword at 0x32C (PanelDesign_Constructor @0x1400e4559). */
    byte hadOriginalTargetContact; /* Serialized as hadOriginalTargetContact (BProperty @0x140103230, byte at this+0x334). Cleared by MapCraft_InitBaseFields (@0x1400f82e4). */
    undefined field15_0x335[3]; /* Not written and not registered; padding before the float at 0x338. */
    float originalTargetCombatValue; /* Serialized as originalTargetCombatValue (FProperty @0x140103230, the last registration). Cleared by MapCraft_InitBaseFields (@0x1400f8299). */
    int mapCraftState; /* Serialized as mapCraftState (IProperty @0x140103230, registered second). Reached through the global state-name table s_mapCraftState_140360330. */
};

typedef struct RadioBeacon RadioBeacon, *PRadioBeacon;

struct RadioBeacon { /* Highfleet 1.163 RadioBeacon: a point on the campaign map that plays a radio station (class name "RadioBeacon", class code 0x40000). 88 bytes (0x58) proven by DynNewSerializable 0x1402024e0: code 0x40000 -> New(0x58) + RadioBeacon_ConstructorDefault 0x1402abf90. vtable 0x140374ba0 (slot 0 = 0x1402abfd0, slot 7 = 0x1402ac160 = PointWithAge_RegisterProperties, saved under the invented name PointWithAge). RadioBeacon_Constructor 0x1402ac0b0 additionally links the new object into the global beacon list (DAT_147fc6db8, 0x18-byte cells). */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). Every class in this bundle is a direct ISerializable child and installs an 8-slot vtable (0 dtor pair, 2/3 shared generic serialize/deserialize over the Property list, 4 ISerializable::SerializeHeader 0x140192950, 5 ISerializable_SetProperty 0x1401922b0, 6 AlwaysReturn1 0x1400055d0, 7 class-specific AddProperty). A Node-derived class would carry a 296-byte Node prefix and a 44-slot table instead. */
    struct Vec2 position; /* serialized as position.x / position.y (PointWithAge_RegisterProperties 0x1402ac160 binds FProperties to +0x48 and +0x4c - no m_ prefix in the key). RadioBeacon_ConstructorDefault zeroes all 8 bytes. */
    float age; /* serialized as age (FProperty bound to +0x50 in 0x1402ac160): the beacon's current station rotation timer. */
    undefined field3_0x54[4]; /* Not written by RadioBeacon_ConstructorDefault 0x1402abf90, RadioBeacon_Constructor 0x1402ac0b0 or the property registration, and read by nothing analysed: hole up to the 0x58 length. */
};

typedef struct Replica Replica, *PReplica;

struct Replica { /* Highfleet 1.163 Replica: the GUI-side twin of a Profile object (class name "Replica", class code 0x104000f). 3792 bytes (0xed0) proven by DynNewSerializable 0x1402024e0: code 0x104000f -> New(0xed0) + Replica_Constructor 0x14012b380. The parent is GUI (3696 = 0xe70): the constructor calls GUI::GUI_2 and Replica's own fields start at 0xe70, which is one 24-byte Link plus 0x48 bytes. Six of those fields are proven by the property registrations in Replica_InitDefaults 0x1401616e0 (m_bind.id, m_lifetime, m_slide, m_portray, m_background, m_portray_scale); the copy constructor 0x14012b280 shows which additional dwords carry state. Warning for the next reader: the function saved as Replica_AddProperties 0x140165b80 does NOT belong to this class - it binds an SProperty string to +0xe70 (buffer +0xe70 / length +0xe80 / capacity +0xe88), which contradicts the Link the real Replica constructor installs there; it is some other GUI child of the same parent. Do not retype +0xe70 from it. */
    struct GUI base; /* Inherited prefix: Replica_Constructor 0x14012b380 and Replica_ConstructorFromPrototype 0x14012b280 both call GUI::GUI_2. GUI is 3696 = 0xe70, exactly where Replica's own members start. */
    struct Link m_bind; /* Link installed by the constructor at +0xe70 (LinkVFTABLE, node +0xe78, id +0xe80) and SetLink'ed to NULL by Replica_InitDefaults 0x1401616e0; Replica_ConstructorFromPrototype re-binds it with ReassignLinkNode. Its id at +0xe80 is the property Replica_InitDefaults registers as "m_bind.id" (I64Property), so the Replica binds to a Profile by id. */
    float m_lifetime; /* serialized as m_lifetime (FProperty at +0xe88 in Replica_InitDefaults 0x1401616e0); default 999999.0f (the constructor writes 0x497423f0 byte-wise). Copied by the copy constructor 0x14012b280. */
    float m_slide; /* serialized as m_slide (FProperty at +0xe8c in 0x1401616e0); default 0. Copied by 0x14012b280. */
    undefined field4_0xe90[4]; /* Zeroed by Replica_InitDefaults 0x1401616e0 (MOV dword [this+0xe90],0) but not copied by 0x14012b280 and not registered as a property: hole. */
    int m_portray; /* serialized as m_portray (IProperty at +0xe94 in 0x1401616e0); default 0, copied by 0x14012b280. Selects the portrait/texture index of the profile picture. */
    undefined field6_0xe98[8]; /* Zeroed as one qword by Replica_InitDefaults 0x1401616e0; the copy constructor 0x14012b280 copies only its first dword. Not serialized: hole. */
    undefined field7_0xea0[8]; /* Zeroed as one qword by Replica_InitDefaults 0x1401616e0; the copy constructor copies only the dword at +0xea4. Not serialized: hole. */
    undefined field8_0xea8[8]; /* Zeroed as one qword by Replica_InitDefaults 0x1401616e0; neither copied nor serialized: hole. */
    undefined field9_0xeb0[4]; /* Zeroed by Replica_InitDefaults 0x1401616e0 (MOV dword [this+0xeb0],0); not copied, not serialized: hole. */
    int m_background; /* serialized as m_background (IProperty at +0xeb4 in 0x1401616e0); default 0, copied by 0x14012b280. */
    float m_portray_scale; /* serialized as m_portray_scale (FProperty at +0xeb8 in 0x1401616e0); default 1.0f (0x3f800000 written byte-wise), copied by 0x14012b280. */
    byte field12_0xebc; /* Default 1 written by Replica_InitDefaults 0x1401616e0 and copied by 0x14012b280, but not registered as a property: a flag, kept as a raw byte. Meaning unknown (hypothesis: the replica is visible/enabled). */
    undefined field13_0xebd[3]; /* Alignment padding between the flag byte at +0xebc and the qword at +0xec0. */
    undefined field14_0xec0[8]; /* Zeroed by Replica_InitDefaults 0x1401616e0 and copied as one qword by 0x14012b280, so it carries state, but no registration or reader names it: hole. */
    byte field15_0xec8; /* Zeroed by Replica_InitDefaults 0x1401616e0; not copied, not serialized: hole (raw byte). */
    undefined field16_0xec9[7]; /* Tail padding: never touched by any analysed function, up to the 0xed0 length. */
};

typedef struct Slider Slider, *PSlider;

struct Slider { /* Highfleet 1.163 Slider (GUI-derived scroll/choice slider, classname string "Slider", class code 0x14000F, vtable 0x1403615C8). 3752 bytes (0xEA8) = GUI 0xE70 + 0x38, proven by DynNewSerializable 0x1402024e0 (`New(0xea8)` for code 0x14000F, then Slider_Constructor 0x14012b4a0). Members 0xE70..0xEA8 are fully covered by the class's own AddProperty (Slider_AddProperty 0x140165cb0, vtable slot 7) plus the default stores in Slider_InitDefaults 0x140161a10. */
    struct GUI base; /* Inherited prefix: parent is GUI (3696 = 0xE70), whose own members end exactly where this class's start. The constructors run GUI::GUI_2 0x14012a910 first and only then overwrite *this with the class vtable, so the vptr lives inside base (base.base.base.vfTable, typed ISerializableVFTABLE *). The table is the 16-slot GUI shape (slot 0 dtor, 1 guard, 2/3 generic serialize/deserialize, 4 Body::SerializeHeader 0x14004f010, 5 0x140025240, 6 shared initialize 0x1401636b0, 7 class AddProperty), not the 8-slot ISerializable one. */
    byte m_render_value; /* Serialized as m_render_value (BProperty registered by Slider_AddProperty 0x140165cb0; the registration copies the byte from this+0xE70). Raw flag byte, not bool. Slider_InitDefaults 0x140161a10 writes the 16-bit 0x0100 at 0xE70 (@0x140161a5c), so this defaults to 0 and m_is_float to 1. */
    byte m_is_float; /* Serialized as m_is_float (BProperty @Slider_AddProperty, byte at this+0xE71). Default 1: Slider_InitDefaults stores the word 0x0100 at 0xE70, i.e. byte 0xE71 = 1. */
    undefined field3_0xe72[2]; /* Never touched: the only write in the byte range is the 16-bit 0x0100 store at 0xE70, which stops at the m_overmax float at 0xE74. Padding between two BProperty bytes and a float. */
    float m_overmax; /* Serialized as m_overmax (FProperty @Slider_AddProperty, MOV from this+0xE74). Slider_InitDefaults zeroes it (@0x140161a66); List_AddItem 0x14015c540 also writes it on the attached slider (this+0xE74 = row count) when the list overflows. */
    struct EscadraName m_backname_bar; /* Serialized as m_backname_bar (SProperty @Slider_AddProperty; the registration's copy reads the length at this+0xE88 and the capacity at this+0xE90, which is this EscadraName's standard 0x20 layout). Default "slider_green" (CopyString @0x140161a44); the default constructor 0x14012b4a0 SSO-initialises length 0xE88 = 0 and capacity 0xE90 = 0xF. */
    undefined field6_0xe98[8]; /* Zeroed as one qword by Slider_InitDefaults (@0x140161a70: param_1[0x1d3] = 0). No property registration and no reader found in the slider code, so the meaning is unknown. */
    int m_slider_index; /* Serialized as m_slider_index (IProperty @Slider_AddProperty, MOV from this+0xEA0). Zeroed by Slider_InitDefaults (@0x140161a7a). */
    float m_slider_l; /* Serialized as m_slider_l (FProperty @Slider_AddProperty). Default 90.0f: Slider_InitDefaults stores 0x42B40000 at this+0xEA4 (@0x140161a84). */
};

typedef struct SLink SLink, *PSLink;

struct SLink { /* Highfleet 1.163 SLink: a serializable link from an object to a Node (class name "SLink", class code 0x100000003 = CODE_SLINK). 104 bytes (0x68) proven by DynNewSerializable 0x1402024e0: code 0x100000003 -> New(0x68) + the inline constructor (same body as SLink_Constructor 0x140194c20). vtable 0x140368e18 (slot 7 = 0x140194f70, saved as SLink_SetClassInfo). */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). Every class in this bundle is a direct ISerializable child and installs an 8-slot vtable (0 dtor pair, 2/3 shared generic serialize/deserialize over the Property list, 4 ISerializable::SerializeHeader 0x140192950, 5 ISerializable_SetProperty 0x1401922b0, 6 AlwaysReturn1 0x1400055d0, 7 class-specific AddProperty). A Node-derived class would carry a 296-byte Node prefix and a 44-slot table instead. */
    struct Link linkBase; /* Secondary base Link at +0x48 (LinkVFTABLE installed there by SLink_Constructor 0x140194c20). Its node pointer (+0x50) is the bound Node and its id (+0x58) caches *(Node+0x78): the constructor detaches from the previous node by walking node->linkList and re-attaches with AddNodeLink, then stores *(node+0x78) into +0x58. */
    undefined field2_0x60[8]; /* The constructor zeroes the first dword (0x140194c20: MOV dword [this+0x4c+0x14],0 i.e. +0x60) and nothing else reads this range; neither SLink_SetClassInfo 0x140194f70 nor SLink_ReleaseChild 0x1401950f0 uses it. Hole, not invented padding. */
};

typedef struct Slot Slot, *PSlot;

struct Slot { /* Highfleet 1.163 Slot: one module mount on a ship body (class name "Slot", class code 0x80000003, RTTI .?AVSlot@@ at COL 0x140380cd0). 192 bytes (0xc0) proven by DynNewSerializable 0x1402024e0: code 0x80000003 -> New(0xc0) + the inline constructor 0x1402b05e0, which runs ISerializable::ISerializable, installs SlotVFTABLE 0x140376118 and then BlankInit 0x1402dd1b0. Members come from the field writer at vtable slot 4 (0x1402dd440, verified instruction by instruction) and the copy constructor 0x1402b04f0. */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). Every class in this bundle is a direct ISerializable child and installs an 8-slot vtable (0 dtor pair, 2/3 shared generic serialize/deserialize over the Property list, 4 ISerializable::SerializeHeader 0x140192950, 5 ISerializable_SetProperty 0x1401922b0, 6 AlwaysReturn1 0x1400055d0, 7 class-specific AddProperty). A Node-derived class would carry a 296-byte Node prefix and a 44-slot table instead. */
    struct Vec2 m_position; /* serialized as m_position.x / m_position.y (0x1402dd440: MOVSS [RBX+0x48] and [RBX+0x4c]); the copy constructor 0x1402b04f0 moves all 8 bytes at once. */
    struct Link m_block; /* serialized as m_block.id (0x1402dd440: CMP qword [RBX+0x58],0 then writes [RBX+0x60]) - a Link at +0x50 whose node pointer is +0x58 and whose id is +0x60, so the key is the id of the block this slot belongs to. The constructor installs LinkVFTABLE at +0x50 (0x1402b05e0) and BlankInit 0x1402dd1b0 calls SetLink(+0x50,NULL). */
    struct Link m_master; /* serialized as m_master.id (0x1402dd440: CMP qword [RBX+0x70],0 then writes [RBX+0x78]) - the Link at +0x68 (LinkVFTABLE installed at +0x68, SetLink(+0x68,NULL) in BlankInit) whose id +0x78 names the master body. m_master is the slot's owning body; m_block the module placed in it. */
    int m_bind; /* serialized as m_bind (0x1402dd440: MOV ESI,[RBX+0x80], integer overload). Zeroed by BlankInit 0x1402dd1b0 (MOV dword [this+0x80],0). Not copied by the copy constructor 0x1402b04f0, so it is recomputed after a copy rather than copied. */
    byte is_master; /* serialized as is_master; default 1 (BlankInit writes the word 0x0101 at +0x84, so is_master = is_slave = 1). Raw byte, not bool. */
    byte is_slave; /* serialized as is_slave; default 1 (see is_master). Raw byte. */
    undefined field7_0x86[2]; /* Not touched by the constructor, copy constructor or serializer: padding between the two flag bytes and the next 8-byte slot. */
    undefined field8_0x88[8]; /* BlankInit 0x1402dd1b0 zeroes the first 4 bytes (MOV dword [this+0x88],0) and nothing reads or copies it, so its type is unknown. Kept as a hole rather than invented padding. */
    struct EscadraName craftOid; /* serialized as craftOid (0x1402dd440: writes the std::string at +0x90 when its length +0xa0 is non-zero, capacity +0xa8; copied by 0x1402b04f0 with CopyString(+0x90) from the source's +0x90). The serializer key has no m_ prefix, so the member keeps the key's name. */
    byte isRightDirection; /* serialized as isRightDirection (0x1402dd440 ends with CHAR [RBX+0xb0]); copied by 0x1402b04f0. Raw byte. */
    undefined field11_0xb1[7]; /* Never written: padding between isRightDirection and the 8-byte m_type word. */
    enum EObjectCode m_type; /* serialized as m_type (0x1402dd440 writes it with the 64-bit overload; copy constructor 0x1402b04f0 does param_1[2].code = *(EObjectCode *)(src+0xb8), i.e. Ghidra itself resolves +0xb8 as an EObjectCode). BlankInit zeroes it. This is the module/part class code occupying the slot. */
};

typedef struct Stats Stats, *PStats;

struct Stats { /* Highfleet 1.163 Stats: the per-part/module definition record the stats table is built from (class name from StatsVFTABLE 0x140372f48, class code 0x803, RTTI .?AVStats@@). 392 bytes (0x188) proven by DynNewSerializable 0x1402024e0: code 0x803 -> New(0x188) + initStats2 0x140281660. NOT the 0x188 record the reference repo calls ammo (that one has no vtable); this class derives from ISerializable and its 60 members are exactly the 60 properties Stats::populateObjects 0x1402821c0 registers, so the layout is complete with a single 3-byte alignment hole at 0x8d. The copy path is initStats1 0x1402815d0 (called from CopyObject 0x1401bfd00), the destructor is 0x140281b80. */
    struct ISerializable base; /* Inherited prefix: parent is ISerializable (72 = 0x48). Every class in this bundle is a direct ISerializable child and installs an 8-slot vtable (0 dtor pair, 2/3 shared generic serialize/deserialize over the Property list, 4 ISerializable::SerializeHeader 0x140192950, 5 ISerializable_SetProperty 0x1401922b0, 6 AlwaysReturn1 0x1400055d0, 7 class-specific AddProperty). A Node-derived class would carry a 296-byte Node prefix and a 44-slot table instead. */
    struct EscadraName m_oid; /* serialized as m_oid (SProperty registered in Stats::populateObjects 0x1402821c0, vtable slot 7). This string is also the key of the global name->index map: BuildStatsNameIndexMap 0x140281fa0 indexes every StatListBase record by its +0x48 EscadraName. Cleared by initStats1 0x1402815d0 / initStats2 0x140281660, freed by Stats_Destructor 0x140281b80. */
    struct EscadraName m_icon_name; /* serialized as m_icon_name (SProperty at +0x68 in 0x1402821c0; it copies the current value into the Property default). */
    int m_price; /* serialized as m_price (IProperty bound to +0x88 in 0x1402821c0; initStats2 0x140281660 zeroes the dword at +0x90 group, and Stats_ConstructorDefault supplies the value). */
    byte m_important; /* serialized as m_important (BProperty at +0x8c, raw byte - never bool). */
    undefined field5_0x8d[3]; /* Alignment padding after the single-byte m_important; no writer or reader found in initStats1/initStats2/Stats_Destructor/populateObjects. */
    float m_timecost; /* serialized as m_timecost (FProperty at +0x90 in 0x1402821c0). */
    float m_repair_cost; /* serialized as m_repair_cost (FProperty at +0x94 in 0x1402821c0). */
    struct CVec<int> m_resources; /* serialized as m_resources (VIProperty - a vector<int> - bound to +0x98 in 0x1402821c0). Stats_Destructor 0x140281b80 frees the buffer at +0x98 and zeroes +0x98/+0xa0/+0xa8, which fixes the 24-byte CVec layout (begin/end/capacity_end). */
    uint m_category; /* serialized as m_category (UiProperty bound to this+0xb0 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    uint m_sort_index; /* serialized as m_sort_index (UiProperty bound to this+0xb4 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_burn_hp_max; /* serialized as m_burn_hp_max (FProperty bound to this+0xb8 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_burn_ignite; /* serialized as m_burn_ignite (FProperty bound to this+0xbc in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_burn_heat; /* serialized as m_burn_heat (FProperty bound to this+0xc0 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_armor; /* serialized as m_mdl_armor (FProperty bound to this+0xc4 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    double m_mdl_fuel_capacity; /* serialized as m_mdl_fuel_capacity (DProperty bound to this+0xc8 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_fuel_need; /* serialized as m_mdl_fuel_need (FProperty bound to this+0xd0 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_mdl_crew_capacity; /* serialized as m_mdl_crew_capacity (IProperty bound to this+0xd4 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_mdl_crew_need; /* serialized as m_mdl_crew_need (IProperty bound to this+0xd8 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_power; /* serialized as m_mdl_power (FProperty bound to this+0xdc in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_power_need; /* serialized as m_mdl_power_need (FProperty bound to this+0xe0 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_mdl_power_priority; /* serialized as m_mdl_power_priority (IProperty bound to this+0xe4 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_ammobox; /* serialized as m_mdl_ammobox (FProperty bound to this+0xe8 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_ammobox_need; /* serialized as m_mdl_ammobox_need (FProperty bound to this+0xec in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_mdl_ammobox_priority; /* serialized as m_mdl_ammobox_priority (IProperty bound to this+0xf0 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_fss_capacity; /* serialized as m_mdl_fss_capacity (FProperty bound to this+0xf4 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_thrust; /* serialized as m_mdl_thrust (FProperty bound to this+0xf8 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_thrust_map; /* serialized as m_mdl_thrust_map (FProperty bound to this+0xfc in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_at; /* serialized as m_mdl_at (FProperty bound to this+0x100 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_leg_force; /* serialized as m_mdl_leg_force (FProperty bound to this+0x104 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_rotation; /* serialized as m_mdl_rotation (FProperty bound to this+0x108 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_radar; /* serialized as m_mdl_radar (FProperty bound to this+0x10c in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_tracking; /* serialized as m_mdl_tracking (FProperty bound to this+0x110 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_mdl_guiding; /* serialized as m_mdl_guiding (IProperty bound to this+0x114 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_elint; /* serialized as m_mdl_elint (FProperty bound to this+0x118 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_irst; /* serialized as m_mdl_irst (FProperty bound to this+0x11c in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_jammer; /* serialized as m_mdl_jammer (FProperty bound to this+0x120 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_lifesupport; /* serialized as m_mdl_lifesupport (FProperty bound to this+0x124 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_mdl_sectors_type; /* serialized as m_mdl_sectors_type (IProperty bound to this+0x128 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_sectors_shift; /* serialized as m_mdl_sectors_shift (FProperty bound to this+0x12c in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_mdl_sectors_threshold; /* serialized as m_mdl_sectors_threshold (FProperty bound to this+0x130 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_signature_ir; /* serialized as m_signature_ir (FProperty bound to this+0x134 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    struct Vec2 m_fxpos; /* serialized as m_fxpos.x / m_fxpos.y - two consecutive FProperty registrations at +0x138 and +0x13c in 0x1402821c0; initStats1 0x1402815d0 zeroes +0x138. */
    int m_weapon_priority; /* serialized as m_weapon_priority (IProperty bound to this+0x140 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_weapon_caliber; /* serialized as m_weapon_caliber (IProperty bound to this+0x144 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_weapon_load_amount; /* serialized as m_weapon_load_amount (IProperty bound to this+0x148 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_weapon_load_time; /* serialized as m_weapon_load_time (FProperty bound to this+0x14c in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_weapon_rate; /* serialized as m_weapon_rate (FProperty bound to this+0x150 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_acceleration_time; /* serialized as m_acceleration_time (FProperty bound to this+0x154 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_launched_speed; /* serialized as m_launched_speed (FProperty bound to this+0x158 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_launched_speed2; /* serialized as m_launched_speed2 (FProperty bound to this+0x15c in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_launched_range; /* serialized as m_launched_range (FProperty bound to this+0x160 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_missile_type; /* serialized as m_missile_type (IProperty bound to this+0x164 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_missile_explosive; /* serialized as m_missile_explosive (FProperty bound to this+0x168 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_missile_explosive_cluster; /* serialized as m_missile_explosive_cluster (FProperty bound to this+0x16c in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_missile_ap; /* serialized as m_missile_ap (FProperty bound to this+0x170 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_missile_agility; /* serialized as m_missile_agility (FProperty bound to this+0x174 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_missile_radar_range; /* serialized as m_missile_radar_range (FProperty bound to this+0x178 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_missile_radar_cone; /* serialized as m_missile_radar_cone (FProperty bound to this+0x17c in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    int m_missile_fuze_type; /* serialized as m_missile_fuze_type (IProperty bound to this+0x180 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
    float m_launched_health; /* serialized as m_launched_health (FProperty bound to this+0x184 in Stats::populateObjects 0x1402821c0, vtable slot 7). */
};

typedef struct struct struct, *Pstruct;

struct struct {
    longlong length;
    longlong maxLength;
};

typedef ulonglong DWORD64;

typedef longlong INT_PTR;

typedef longlong LONG_PTR;

typedef ulonglong *PDWORD64;

typedef ulonglong ULONG_PTR;

typedef ULONG_PTR SIZE_T;

typedef ulonglong UINT_PTR;

typedef longlong __time64_t;

typedef int errno_t;

typedef ulonglong size_t;

typedef struct _Locimp _Locimp, *P_Locimp;

struct _Locimp { /* PlaceHolder Structure */
};

typedef struct facet facet, *Pfacet;

struct facet { /* PlaceHolder Structure */
};

typedef struct id id, *Pid;

struct id { /* PlaceHolder Structure */
};

typedef struct _Fac_tidy_reg_t _Fac_tidy_reg_t, *P_Fac_tidy_reg_t;

struct _Fac_tidy_reg_t { /* PlaceHolder Structure */
};

typedef struct _Facet_base _Facet_base, *P_Facet_base;

struct _Facet_base { /* PlaceHolder Structure */
};

typedef struct _Lockit _Lockit, *P_Lockit;

struct _Lockit { /* PlaceHolder Structure */
};

typedef struct _Vector_const_iterator<class_std::_Vector_val<struct_std::_Simple_types<struct_CHN*___ptr64>_>_> _Vector_const_iterator<class_std::_Vector_val<struct_std::_Simple_types<struct_CHN*___ptr64>_>_>, *P_Vector_const_iterator<class_std::_Vector_val<struct_std::_Simple_types<struct_CHN*___ptr64>_>_>;

struct _Vector_const_iterator<class_std::_Vector_val<struct_std::_Simple_types<struct_CHN*___ptr64>_>_> { /* PlaceHolder Structure */
};

typedef struct _Vector_iterator<class_std::_Vector_val<struct_std::_Simple_types<struct_CHN*___ptr64>_>_> _Vector_iterator<class_std::_Vector_val<struct_std::_Simple_types<struct_CHN*___ptr64>_>_>, *P_Vector_iterator<class_std::_Vector_val<struct_std::_Simple_types<struct_CHN*___ptr64>_>_>;

struct _Vector_iterator<class_std::_Vector_val<struct_std::_Simple_types<struct_CHN*___ptr64>_>_> { /* PlaceHolder Structure */
};

typedef struct basic_filebuf<char,struct_std::char_traits<char>_> basic_filebuf<char,struct_std::char_traits<char>_>, *Pbasic_filebuf<char,struct_std::char_traits<char>_>;

struct basic_filebuf<char,struct_std::char_traits<char>_> { /* PlaceHolder Structure */
};

typedef struct basic_ios<char,struct_std::char_traits<char>_> basic_ios<char,struct_std::char_traits<char>_>, *Pbasic_ios<char,struct_std::char_traits<char>_>;

struct basic_ios<char,struct_std::char_traits<char>_> { /* PlaceHolder Structure */
};

typedef struct basic_istream<char,struct_std::char_traits<char>_> basic_istream<char,struct_std::char_traits<char>_>, *Pbasic_istream<char,struct_std::char_traits<char>_>;

struct basic_istream<char,struct_std::char_traits<char>_> { /* PlaceHolder Structure */
};

typedef struct basic_ostream<char,struct_std::char_traits<char>_> basic_ostream<char,struct_std::char_traits<char>_>, *Pbasic_ostream<char,struct_std::char_traits<char>_>;

struct basic_ostream<char,struct_std::char_traits<char>_> { /* PlaceHolder Structure */
};

typedef struct basic_streambuf<char,struct_std::char_traits<char>_> basic_streambuf<char,struct_std::char_traits<char>_>, *Pbasic_streambuf<char,struct_std::char_traits<char>_>;

struct basic_streambuf<char,struct_std::char_traits<char>_> { /* PlaceHolder Structure */
};

typedef struct basic_string<char,struct_std::char_traits<char>,class_std::allocator<char>_> basic_string<char,struct_std::char_traits<char>,class_std::allocator<char>_>, *Pbasic_string<char,struct_std::char_traits<char>,class_std::allocator<char>_>;

struct basic_string<char,struct_std::char_traits<char>,class_std::allocator<char>_> { /* PlaceHolder Structure */
};

typedef struct codecvt<char,char,struct__Mbstatet> codecvt<char,char,struct__Mbstatet>, *Pcodecvt<char,char,struct__Mbstatet>;

struct codecvt<char,char,struct__Mbstatet> { /* PlaceHolder Structure */
};

typedef struct codecvt_base codecvt_base, *Pcodecvt_base;

struct codecvt_base { /* PlaceHolder Structure */
};

typedef struct exception exception, *Pexception;

struct exception { /* PlaceHolder Structure */
};

typedef struct fpos<struct__Mbstatet> fpos<struct__Mbstatet>, *Pfpos<struct__Mbstatet>;

struct fpos<struct__Mbstatet> { /* PlaceHolder Structure */
};

typedef struct ios_base ios_base, *Pios_base;

struct ios_base { /* PlaceHolder Structure */
};

typedef struct locale locale, *Plocale;

struct locale { /* PlaceHolder Structure */
};

typedef struct pair<struct_tagFRAMEDATA*___ptr64,struct_tagFRAMEDATA*___ptr64> pair<struct_tagFRAMEDATA*___ptr64,struct_tagFRAMEDATA*___ptr64>, *Ppair<struct_tagFRAMEDATA*___ptr64,struct_tagFRAMEDATA*___ptr64>;

struct pair<struct_tagFRAMEDATA*___ptr64,struct_tagFRAMEDATA*___ptr64> { /* PlaceHolder Structure */
};

typedef struct vector<struct_CHN*___ptr64,class_std::allocator<struct_CHN*___ptr64>_> vector<struct_CHN*___ptr64,class_std::allocator<struct_CHN*___ptr64>_>, *Pvector<struct_CHN*___ptr64,class_std::allocator<struct_CHN*___ptr64>_>;

struct vector<struct_CHN*___ptr64,class_std::allocator<struct_CHN*___ptr64>_> { /* PlaceHolder Structure */
};

typedef struct vector<unsigned___int64,class_std::allocator<unsigned___int64>_> vector<unsigned___int64,class_std::allocator<unsigned___int64>_>, *Pvector<unsigned___int64,class_std::allocator<unsigned___int64>_>;

struct vector<unsigned___int64,class_std::allocator<unsigned___int64>_> { /* PlaceHolder Structure */
};

typedef struct _Mbstatet _Mbstatet, *P_Mbstatet;

struct _Mbstatet { /* PlaceHolder Structure */
};

typedef struct MRECmpImpl MRECmpImpl, *PMRECmpImpl;

struct MRECmpImpl { /* PlaceHolder Structure */
};

typedef struct tagFRAMEDATA tagFRAMEDATA, *PtagFRAMEDATA;

struct tagFRAMEDATA { /* PlaceHolder Structure */
};

typedef struct IMAGE_DOS_HEADER IMAGE_DOS_HEADER, *PIMAGE_DOS_HEADER;

struct IMAGE_DOS_HEADER {
    char e_magic[2]; /* Magic number */
    word e_cblp; /* Bytes of last page */
    word e_cp; /* Pages in file */
    word e_crlc; /* Relocations */
    word e_cparhdr; /* Size of header in paragraphs */
    word e_minalloc; /* Minimum extra paragraphs needed */
    word e_maxalloc; /* Maximum extra paragraphs needed */
    word e_ss; /* Initial (relative) SS value */
    word e_sp; /* Initial SP value */
    word e_csum; /* Checksum */
    word e_ip; /* Initial IP value */
    word e_cs; /* Initial (relative) CS value */
    word e_lfarlc; /* File address of relocation table */
    word e_ovno; /* Overlay number */
    word e_res[4][4]; /* Reserved words */
    word e_oemid; /* OEM identifier (for e_oeminfo) */
    word e_oeminfo; /* OEM information; e_oemid specific */
    word e_res2[10][10]; /* Reserved words */
    dword e_lfanew; /* File address of new exe header */
    byte e_program[264]; /* Actual DOS program */
};

typedef struct _s_ThrowInfo _s_ThrowInfo, *P_s_ThrowInfo;

typedef int PMFN;

struct _s_ThrowInfo {
    uint attributes;
    PMFN pmfnUnwind;
    int pForwardCompat;
    int pCatchableTypeArray;
};

typedef struct _s_ThrowInfo ThrowInfo;

typedef struct _CONTEXT _CONTEXT, *P_CONTEXT;

typedef ulong DWORD;

typedef ushort WORD;

typedef union _union_54 _union_54, *P_union_54;

typedef struct _M128A _M128A, *P_M128A;

typedef struct _M128A M128A;

typedef struct _XSAVE_FORMAT _XSAVE_FORMAT, *P_XSAVE_FORMAT;

typedef struct _XSAVE_FORMAT XSAVE_FORMAT;

typedef XSAVE_FORMAT XMM_SAVE_AREA32;

typedef struct _struct_55 _struct_55, *P_struct_55;

typedef ulonglong ULONGLONG;

typedef longlong LONGLONG;

typedef uchar BYTE;

struct _M128A {
    ULONGLONG Low;
    LONGLONG High;
};

struct _XSAVE_FORMAT {
    WORD ControlWord;
    WORD StatusWord;
    BYTE TagWord;
    BYTE Reserved1;
    WORD ErrorOpcode;
    DWORD ErrorOffset;
    WORD ErrorSelector;
    WORD Reserved2;
    DWORD DataOffset;
    WORD DataSelector;
    WORD Reserved3;
    DWORD MxCsr;
    DWORD MxCsr_Mask;
    M128A FloatRegisters[8];
    M128A XmmRegisters[16];
    BYTE Reserved4[96];
};

struct _struct_55 {
    M128A Header[2];
    M128A Legacy[8];
    M128A Xmm0;
    M128A Xmm1;
    M128A Xmm2;
    M128A Xmm3;
    M128A Xmm4;
    M128A Xmm5;
    M128A Xmm6;
    M128A Xmm7;
    M128A Xmm8;
    M128A Xmm9;
    M128A Xmm10;
    M128A Xmm11;
    M128A Xmm12;
    M128A Xmm13;
    M128A Xmm14;
    M128A Xmm15;
};

union _union_54 {
    XMM_SAVE_AREA32 FltSave;
    struct _struct_55 s;
};

struct _CONTEXT {
    DWORD64 P1Home;
    DWORD64 P2Home;
    DWORD64 P3Home;
    DWORD64 P4Home;
    DWORD64 P5Home;
    DWORD64 P6Home;
    DWORD ContextFlags;
    DWORD MxCsr;
    WORD SegCs;
    WORD SegDs;
    WORD SegEs;
    WORD SegFs;
    WORD SegGs;
    WORD SegSs;
    DWORD EFlags;
    DWORD64 Dr0;
    DWORD64 Dr1;
    DWORD64 Dr2;
    DWORD64 Dr3;
    DWORD64 Dr6;
    DWORD64 Dr7;
    DWORD64 Rax;
    DWORD64 Rcx;
    DWORD64 Rdx;
    DWORD64 Rbx;
    DWORD64 Rsp;
    DWORD64 Rbp;
    DWORD64 Rsi;
    DWORD64 Rdi;
    DWORD64 R8;
    DWORD64 R9;
    DWORD64 R10;
    DWORD64 R11;
    DWORD64 R12;
    DWORD64 R13;
    DWORD64 R14;
    DWORD64 R15;
    DWORD64 Rip;
    union _union_54 u;
    M128A VectorRegister[26];
    DWORD64 VectorControl;
    DWORD64 DebugControl;
    DWORD64 LastBranchToRip;
    DWORD64 LastBranchFromRip;
    DWORD64 LastExceptionToRip;
    DWORD64 LastExceptionFromRip;
};

typedef enum _EXCEPTION_DISPOSITION {
    ExceptionContinueExecution=0,
    ExceptionContinueSearch=1,
    ExceptionNestedException=2,
    ExceptionCollidedUnwind=3
} _EXCEPTION_DISPOSITION;

typedef struct _EXCEPTION_POINTERS _EXCEPTION_POINTERS, *P_EXCEPTION_POINTERS;

typedef struct _EXCEPTION_RECORD _EXCEPTION_RECORD, *P_EXCEPTION_RECORD;

typedef struct _EXCEPTION_RECORD EXCEPTION_RECORD;

typedef EXCEPTION_RECORD *PEXCEPTION_RECORD;

typedef struct _CONTEXT *PCONTEXT;

typedef void *PVOID;

struct _EXCEPTION_RECORD {
    DWORD ExceptionCode;
    DWORD ExceptionFlags;
    struct _EXCEPTION_RECORD *ExceptionRecord;
    PVOID ExceptionAddress;
    DWORD NumberParameters;
    ULONG_PTR ExceptionInformation[15];
};

struct _EXCEPTION_POINTERS {
    PEXCEPTION_RECORD ExceptionRecord;
    PCONTEXT ContextRecord;
};

typedef enum _EXCEPTION_DISPOSITION EXCEPTION_DISPOSITION;

typedef struct _GUID _GUID, *P_GUID;

struct _GUID {
    ulong Data1;
    ushort Data2;
    ushort Data3;
    uchar Data4[8];
};


/* WARNING! conflicting data type names: /guiddef.h/GUID - /GUID */

typedef GUID IID;

typedef struct _iobuf _iobuf, *P_iobuf;

struct _iobuf {
    char *_ptr;
    int _cnt;
    char *_base;
    int _flag;
    int _file;
    int _charbuf;
    int _bufsiz;
    char *_tmpfname;
};

typedef struct _iobuf FILE;

typedef uint UINT;

typedef UINT MMRESULT;

typedef struct DotNetPdbInfo DotNetPdbInfo, *PDotNetPdbInfo;

struct DotNetPdbInfo {
    char signature[4];
    GUID guid;
    dword age;
    char pdbpath[57];
};

typedef struct IMAGE_DATA_DIRECTORY IMAGE_DATA_DIRECTORY, *PIMAGE_DATA_DIRECTORY;

struct IMAGE_DATA_DIRECTORY {
    ImageBaseOffset32 VirtualAddress;
    dword Size;
};

typedef struct IMAGE_DEBUG_DIRECTORY IMAGE_DEBUG_DIRECTORY, *PIMAGE_DEBUG_DIRECTORY;

struct IMAGE_DEBUG_DIRECTORY {
    dword Characteristics;
    dword TimeDateStamp;
    word MajorVersion;
    word MinorVersion;
    dword Type;
    dword SizeOfData;
    dword AddressOfRawData;
    dword PointerToRawData;
};

typedef struct IMAGE_DIRECTORY_ENTRY_EXPORT IMAGE_DIRECTORY_ENTRY_EXPORT, *PIMAGE_DIRECTORY_ENTRY_EXPORT;

struct IMAGE_DIRECTORY_ENTRY_EXPORT {
    dword Characteristics;
    dword TimeDateStamp;
    word MajorVersion;
    word MinorVersion;
    dword Name;
    dword Base;
    dword NumberOfFunctions;
    dword NumberOfNames;
    dword AddressOfFunctions;
    dword AddressOfNames;
    dword AddressOfNameOrdinals;
};

typedef struct IMAGE_FILE_HEADER IMAGE_FILE_HEADER, *PIMAGE_FILE_HEADER;

struct IMAGE_FILE_HEADER {
    word Machine; /* 34404 */
    word NumberOfSections;
    dword TimeDateStamp;
    dword PointerToSymbolTable;
    dword NumberOfSymbols;
    word SizeOfOptionalHeader;
    word Characteristics;
};

typedef enum IMAGE_GUARD_FLAGS {
    IMAGE_GUARD_CF_INSTRUMENTED=256,
    IMAGE_GUARD_CFW_INSTRUMENTED=512,
    IMAGE_GUARD_CF_FUNCTION_TABLE_PRESENT=1024,
    IMAGE_GUARD_SECURITY_COOKIE_UNUSED=2048,
    IMAGE_GUARD_PROTECT_DELAYLOAD_IAT=4096,
    IMAGE_GUARD_DELAYLOAD_IAT_IN_ITS_OWN_SECTION=8192,
    IMAGE_GUARD_CF_EXPORT_SUPPRESSION_INFO_PRESENT=16384,
    IMAGE_GUARD_CF_ENABLE_EXPORT_SUPPRESSION=32768,
    IMAGE_GUARD_CF_LONGJUMP_TABLE_PRESENT=65536,
    IMAGE_GUARD_RF_INSTRUMENTED=131072,
    IMAGE_GUARD_RF_ENABLE=262144,
    IMAGE_GUARD_RF_STRICT=524288,
    IMAGE_GUARD_CF_FUNCTION_TABLE_SIZE_MASK_1=268435456,
    IMAGE_GUARD_CF_FUNCTION_TABLE_SIZE_MASK_2=536870912,
    IMAGE_GUARD_CF_FUNCTION_TABLE_SIZE_MASK_4=1073741824,
    IMAGE_GUARD_CF_FUNCTION_TABLE_SIZE_MASK_8=2147483648
} IMAGE_GUARD_FLAGS;

typedef struct IMAGE_LOAD_CONFIG_CODE_INTEGRITY IMAGE_LOAD_CONFIG_CODE_INTEGRITY, *PIMAGE_LOAD_CONFIG_CODE_INTEGRITY;

struct IMAGE_LOAD_CONFIG_CODE_INTEGRITY {
    word Flags;
    word Catalog;
    dword CatalogOffset;
    dword Reserved;
};

typedef struct IMAGE_LOAD_CONFIG_DIRECTORY64 IMAGE_LOAD_CONFIG_DIRECTORY64, *PIMAGE_LOAD_CONFIG_DIRECTORY64;

struct IMAGE_LOAD_CONFIG_DIRECTORY64 {
    dword Size;
    dword TimeDateStamp;
    word MajorVersion;
    word MinorVersion;
    dword GlobalFlagsClear;
    dword GlobalFlagsSet;
    dword CriticalSectionDefaultTimeout;
    qword DeCommitFreeBlockThreshold;
    qword DeCommitTotalFreeThreshold;
    pointer64 LockPrefixTable;
    qword MaximumAllocationSize;
    qword VirtualMemoryThreshold;
    qword ProcessAffinityMask;
    dword ProcessHeapFlags;
    word CsdVersion;
    word DependentLoadFlags;
    pointer64 EditList;
    pointer64 SecurityCookie;
    pointer64 SEHandlerTable;
    qword SEHandlerCount;
    pointer64 GuardCFCCheckFunctionPointer;
    pointer64 GuardCFDispatchFunctionPointer;
    pointer64 GuardCFFunctionTable;
    qword GuardCFFunctionCount;
    enum IMAGE_GUARD_FLAGS GuardFlags;
    struct IMAGE_LOAD_CONFIG_CODE_INTEGRITY CodeIntegrity;
    pointer64 GuardAddressTakenIatEntryTable;
    qword GuardAddressTakenIatEntryCount;
    pointer64 GuardLongJumpTargetTable;
    qword GuardLongJumpTargetCount;
    pointer64 DynamicValueRelocTable;
    pointer64 CHPEMetadataPointer;
    pointer64 GuardRFFailureRoutine;
    pointer64 GuardRFFailureRoutineFunctionPointer;
    dword DynamicValueRelocTableOffset;
    word DynamicValueRelocTableSection;
    word Reserved1;
    pointer64 GuardRFVerifyStackPointerFunctionPointer;
    dword HotPatchTableOffset;
    dword Reserved2;
    qword Reserved3;
};

typedef struct IMAGE_NT_HEADERS64 IMAGE_NT_HEADERS64, *PIMAGE_NT_HEADERS64;

typedef struct IMAGE_OPTIONAL_HEADER64 IMAGE_OPTIONAL_HEADER64, *PIMAGE_OPTIONAL_HEADER64;

struct IMAGE_OPTIONAL_HEADER64 {
    word Magic;
    byte MajorLinkerVersion;
    byte MinorLinkerVersion;
    dword SizeOfCode;
    dword SizeOfInitializedData;
    dword SizeOfUninitializedData;
    ImageBaseOffset32 AddressOfEntryPoint;
    ImageBaseOffset32 BaseOfCode;
    pointer64 ImageBase;
    dword SectionAlignment;
    dword FileAlignment;
    word MajorOperatingSystemVersion;
    word MinorOperatingSystemVersion;
    word MajorImageVersion;
    word MinorImageVersion;
    word MajorSubsystemVersion;
    word MinorSubsystemVersion;
    dword Win32VersionValue;
    dword SizeOfImage;
    dword SizeOfHeaders;
    dword CheckSum;
    word Subsystem;
    word DllCharacteristics;
    qword SizeOfStackReserve;
    qword SizeOfStackCommit;
    qword SizeOfHeapReserve;
    qword SizeOfHeapCommit;
    dword LoaderFlags;
    dword NumberOfRvaAndSizes;
    struct IMAGE_DATA_DIRECTORY DataDirectory[16];
};

struct IMAGE_NT_HEADERS64 {
    char Signature[4];
    struct IMAGE_FILE_HEADER FileHeader;
    struct IMAGE_OPTIONAL_HEADER64 OptionalHeader;
};

typedef struct IMAGE_RESOURCE_DATA_ENTRY IMAGE_RESOURCE_DATA_ENTRY, *PIMAGE_RESOURCE_DATA_ENTRY;

struct IMAGE_RESOURCE_DATA_ENTRY {
    dword OffsetToData;
    dword Size;
    dword CodePage;
    dword Reserved;
};

typedef struct IMAGE_RESOURCE_DIR_STRING_U_16 IMAGE_RESOURCE_DIR_STRING_U_16, *PIMAGE_RESOURCE_DIR_STRING_U_16;

typedef unsigned short    wchar16;
struct IMAGE_RESOURCE_DIR_STRING_U_16 {
    word Length;
    wchar16 NameString[8];
};

typedef struct IMAGE_RESOURCE_DIRECTORY IMAGE_RESOURCE_DIRECTORY, *PIMAGE_RESOURCE_DIRECTORY;

struct IMAGE_RESOURCE_DIRECTORY {
    dword Characteristics;
    dword TimeDateStamp;
    word MajorVersion;
    word MinorVersion;
    word NumberOfNamedEntries;
    word NumberOfIdEntries;
};

typedef union IMAGE_RESOURCE_DIRECTORY_ENTRY IMAGE_RESOURCE_DIRECTORY_ENTRY, *PIMAGE_RESOURCE_DIRECTORY_ENTRY;

typedef union IMAGE_RESOURCE_DIRECTORY_ENTRY_NameUnion IMAGE_RESOURCE_DIRECTORY_ENTRY_NameUnion, *PIMAGE_RESOURCE_DIRECTORY_ENTRY_NameUnion;

typedef union IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryUnion IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryUnion, *PIMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryUnion;

typedef struct IMAGE_RESOURCE_DIRECTORY_ENTRY_NameStruct IMAGE_RESOURCE_DIRECTORY_ENTRY_NameStruct, *PIMAGE_RESOURCE_DIRECTORY_ENTRY_NameStruct;

typedef struct IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryStruct IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryStruct, *PIMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryStruct;

struct IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryStruct {
    dword OffsetToDirectory;
    dword DataIsDirectory;
};

union IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryUnion {
    dword OffsetToData;
    struct IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryStruct IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryStruct;
};

struct IMAGE_RESOURCE_DIRECTORY_ENTRY_NameStruct {
    dword NameOffset;
    dword NameIsString;
};

union IMAGE_RESOURCE_DIRECTORY_ENTRY_NameUnion {
    struct IMAGE_RESOURCE_DIRECTORY_ENTRY_NameStruct IMAGE_RESOURCE_DIRECTORY_ENTRY_NameStruct;
    dword Name;
    word Id;
};

union IMAGE_RESOURCE_DIRECTORY_ENTRY {
    union IMAGE_RESOURCE_DIRECTORY_ENTRY_NameUnion NameUnion;
    union IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryUnion DirectoryUnion;
};

typedef struct IMAGE_SECTION_HEADER IMAGE_SECTION_HEADER, *PIMAGE_SECTION_HEADER;

typedef union Misc Misc, *PMisc;

typedef enum SectionFlags {
    IMAGE_SCN_TYPE_NO_PAD=8,
    IMAGE_SCN_RESERVED_0001=16,
    IMAGE_SCN_CNT_CODE=32,
    IMAGE_SCN_CNT_INITIALIZED_DATA=64,
    IMAGE_SCN_CNT_UNINITIALIZED_DATA=128,
    IMAGE_SCN_LNK_OTHER=256,
    IMAGE_SCN_LNK_INFO=512,
    IMAGE_SCN_RESERVED_0040=1024,
    IMAGE_SCN_LNK_REMOVE=2048,
    IMAGE_SCN_LNK_COMDAT=4096,
    IMAGE_SCN_GPREL=32768,
    IMAGE_SCN_MEM_16BIT=131072,
    IMAGE_SCN_MEM_PURGEABLE=131072,
    IMAGE_SCN_MEM_LOCKED=262144,
    IMAGE_SCN_MEM_PRELOAD=524288,
    IMAGE_SCN_ALIGN_1BYTES=1048576,
    IMAGE_SCN_ALIGN_2BYTES=2097152,
    IMAGE_SCN_ALIGN_4BYTES=3145728,
    IMAGE_SCN_ALIGN_8BYTES=4194304,
    IMAGE_SCN_ALIGN_16BYTES=5242880,
    IMAGE_SCN_ALIGN_32BYTES=6291456,
    IMAGE_SCN_ALIGN_64BYTES=7340032,
    IMAGE_SCN_ALIGN_128BYTES=8388608,
    IMAGE_SCN_ALIGN_256BYTES=9437184,
    IMAGE_SCN_ALIGN_512BYTES=10485760,
    IMAGE_SCN_ALIGN_1024BYTES=11534336,
    IMAGE_SCN_ALIGN_2048BYTES=12582912,
    IMAGE_SCN_ALIGN_4096BYTES=13631488,
    IMAGE_SCN_ALIGN_8192BYTES=14680064,
    IMAGE_SCN_LNK_NRELOC_OVFL=16777216,
    IMAGE_SCN_MEM_DISCARDABLE=33554432,
    IMAGE_SCN_MEM_NOT_CACHED=67108864,
    IMAGE_SCN_MEM_NOT_PAGED=134217728,
    IMAGE_SCN_MEM_SHARED=268435456,
    IMAGE_SCN_MEM_EXECUTE=536870912,
    IMAGE_SCN_MEM_READ=1073741824,
    IMAGE_SCN_MEM_WRITE=2147483648
} SectionFlags;

union Misc {
    dword PhysicalAddress;
    dword VirtualSize;
};

struct IMAGE_SECTION_HEADER {
    char Name[8];
    union Misc Misc;
    ImageBaseOffset32 VirtualAddress;
    dword SizeOfRawData;
    dword PointerToRawData;
    dword PointerToRelocations;
    dword PointerToLinenumbers;
    word NumberOfRelocations;
    word NumberOfLinenumbers;
    enum SectionFlags Characteristics;
};

typedef struct IMAGE_THUNK_DATA64 IMAGE_THUNK_DATA64, *PIMAGE_THUNK_DATA64;

struct IMAGE_THUNK_DATA64 {
    qword StartAddressOfRawData;
    qword EndAddressOfRawData;
    qword AddressOfIndex;
    qword AddressOfCallBacks;
    dword SizeOfZeroFill;
    dword Characteristics;
};

typedef longlong fpos_t;

typedef int (*_onexit_t)(void);

typedef struct tm tm, *Ptm;

struct tm {
    int tm_sec;
    int tm_min;
    int tm_hour;
    int tm_mday;
    int tm_mon;
    int tm_year;
    int tm_wday;
    int tm_yday;
    int tm_isdst;
};

typedef ulonglong uintptr_t;

typedef struct _MEMORYSTATUS _MEMORYSTATUS, *P_MEMORYSTATUS;

struct _MEMORYSTATUS {
    DWORD dwLength;
    DWORD dwMemoryLoad;
    SIZE_T dwTotalPhys;
    SIZE_T dwAvailPhys;
    SIZE_T dwTotalPageFile;
    SIZE_T dwAvailPageFile;
    SIZE_T dwTotalVirtual;
    SIZE_T dwAvailVirtual;
};

typedef struct _OVERLAPPED _OVERLAPPED, *P_OVERLAPPED;

typedef union _union_540 _union_540, *P_union_540;

typedef void *HANDLE;

typedef struct _struct_541 _struct_541, *P_struct_541;

struct _struct_541 {
    DWORD Offset;
    DWORD OffsetHigh;
};

union _union_540 {
    struct _struct_541 s;
    PVOID Pointer;
};

struct _OVERLAPPED {
    ULONG_PTR Internal;
    ULONG_PTR InternalHigh;
    union _union_540 u;
    HANDLE hEvent;
};

typedef struct _SECURITY_ATTRIBUTES _SECURITY_ATTRIBUTES, *P_SECURITY_ATTRIBUTES;

typedef void *LPVOID;

typedef int BOOL;

struct _SECURITY_ATTRIBUTES {
    DWORD nLength;
    LPVOID lpSecurityDescriptor;
    BOOL bInheritHandle;
};

typedef struct _STARTUPINFOW _STARTUPINFOW, *P_STARTUPINFOW;

typedef wchar_t WCHAR;

typedef WCHAR *LPWSTR;

typedef BYTE *LPBYTE;

struct _STARTUPINFOW {
    DWORD cb;
    LPWSTR lpReserved;
    LPWSTR lpDesktop;
    LPWSTR lpTitle;
    DWORD dwX;
    DWORD dwY;
    DWORD dwXSize;
    DWORD dwYSize;
    DWORD dwXCountChars;
    DWORD dwYCountChars;
    DWORD dwFillAttribute;
    DWORD dwFlags;
    WORD wShowWindow;
    WORD cbReserved2;
    LPBYTE lpReserved2;
    HANDLE hStdInput;
    HANDLE hStdOutput;
    HANDLE hStdError;
};

typedef struct _SYSTEMTIME _SYSTEMTIME, *P_SYSTEMTIME;

struct _SYSTEMTIME {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
};

typedef struct _WIN32_FIND_DATAA _WIN32_FIND_DATAA, *P_WIN32_FIND_DATAA;

typedef struct _FILETIME _FILETIME, *P_FILETIME;

typedef struct _FILETIME FILETIME;

typedef char CHAR;

struct _FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
};

struct _WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    CHAR cFileName[260];
    CHAR cAlternateFileName[14];
};

typedef struct _RTL_CRITICAL_SECTION _RTL_CRITICAL_SECTION, *P_RTL_CRITICAL_SECTION;

typedef struct _RTL_CRITICAL_SECTION *PRTL_CRITICAL_SECTION;

typedef PRTL_CRITICAL_SECTION LPCRITICAL_SECTION;

typedef struct _RTL_CRITICAL_SECTION_DEBUG _RTL_CRITICAL_SECTION_DEBUG, *P_RTL_CRITICAL_SECTION_DEBUG;

typedef struct _RTL_CRITICAL_SECTION_DEBUG *PRTL_CRITICAL_SECTION_DEBUG;

typedef long LONG;

typedef struct _LIST_ENTRY _LIST_ENTRY, *P_LIST_ENTRY;

typedef struct _LIST_ENTRY LIST_ENTRY;

struct _RTL_CRITICAL_SECTION {
    PRTL_CRITICAL_SECTION_DEBUG DebugInfo;
    LONG LockCount;
    LONG RecursionCount;
    HANDLE OwningThread;
    HANDLE LockSemaphore;
    ULONG_PTR SpinCount;
};

struct _LIST_ENTRY {
    struct _LIST_ENTRY *Flink;
    struct _LIST_ENTRY *Blink;
};

struct _RTL_CRITICAL_SECTION_DEBUG {
    WORD Type;
    WORD CreatorBackTraceIndex;
    struct _RTL_CRITICAL_SECTION *CriticalSection;
    LIST_ENTRY ProcessLocksList;
    DWORD EntryCount;
    DWORD ContentionCount;
    DWORD Flags;
    WORD CreatorBackTraceIndexHigh;
    WORD SpareWORD;
};

typedef struct _MEMORYSTATUS *LPMEMORYSTATUS;

typedef struct _OVERLAPPED *LPOVERLAPPED;

typedef struct _SECURITY_ATTRIBUTES *LPSECURITY_ATTRIBUTES;

typedef struct _STARTUPINFOW *LPSTARTUPINFOW;

typedef struct _SYSTEMTIME *LPSYSTEMTIME;

typedef LONG (*PTOP_LEVEL_EXCEPTION_FILTER)(struct _EXCEPTION_POINTERS *);

typedef PTOP_LEVEL_EXCEPTION_FILTER LPTOP_LEVEL_EXCEPTION_FILTER;

typedef struct _WIN32_FIND_DATAA *LPWIN32_FIND_DATAA;

typedef WORD ATOM;

typedef INT_PTR (*FARPROC)(void);

typedef struct HBRUSH__ HBRUSH__, *PHBRUSH__;

typedef struct HBRUSH__ *HBRUSH;

struct HBRUSH__ {
    int unused;
};

typedef struct HICON__ HICON__, *PHICON__;

typedef struct HICON__ *HICON;

typedef HICON HCURSOR;

struct HICON__ {
    int unused;
};

typedef void *HGDIOBJ;

typedef struct HINSTANCE__ HINSTANCE__, *PHINSTANCE__;

typedef struct HINSTANCE__ *HINSTANCE;

struct HINSTANCE__ {
    int unused;
};

typedef struct HMENU__ HMENU__, *PHMENU__;

typedef struct HMENU__ *HMENU;

struct HMENU__ {
    int unused;
};

typedef HINSTANCE HMODULE;

typedef struct HWND__ HWND__, *PHWND__;

typedef struct HWND__ *HWND;

struct HWND__ {
    int unused;
};

typedef int INT;

typedef LONG_PTR LPARAM;

typedef DWORD *LPDWORD;

typedef struct _FILETIME *LPFILETIME;

typedef struct tagPOINT tagPOINT, *PtagPOINT;

typedef struct tagPOINT *LPPOINT;

struct tagPOINT {
    LONG x;
    LONG y;
};

typedef struct tagRECT tagRECT, *PtagRECT;

typedef struct tagRECT *LPRECT;

struct tagRECT {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
};

typedef WORD *LPWORD;

typedef LONG_PTR LRESULT;

typedef BYTE *PBYTE;

typedef struct tagPOINT POINT;

typedef uint *PUINT;

typedef struct tagRECT RECT;

typedef UINT_PTR WPARAM;

typedef struct _KNONVOLATILE_CONTEXT_POINTERS _KNONVOLATILE_CONTEXT_POINTERS, *P_KNONVOLATILE_CONTEXT_POINTERS;

typedef union _union_61 _union_61, *P_union_61;

typedef union _union_63 _union_63, *P_union_63;

typedef struct _M128A *PM128A;

typedef struct _struct_62 _struct_62, *P_struct_62;

typedef struct _struct_64 _struct_64, *P_struct_64;

struct _struct_62 {
    PM128A Xmm0;
    PM128A Xmm1;
    PM128A Xmm2;
    PM128A Xmm3;
    PM128A Xmm4;
    PM128A Xmm5;
    PM128A Xmm6;
    PM128A Xmm7;
    PM128A Xmm8;
    PM128A Xmm9;
    PM128A Xmm10;
    PM128A Xmm11;
    PM128A Xmm12;
    PM128A Xmm13;
    PM128A Xmm14;
    PM128A Xmm15;
};

union _union_61 {
    PM128A FloatingContext[16];
    struct _struct_62 s;
};

struct _struct_64 {
    PDWORD64 Rax;
    PDWORD64 Rcx;
    PDWORD64 Rdx;
    PDWORD64 Rbx;
    PDWORD64 Rsp;
    PDWORD64 Rbp;
    PDWORD64 Rsi;
    PDWORD64 Rdi;
    PDWORD64 R8;
    PDWORD64 R9;
    PDWORD64 R10;
    PDWORD64 R11;
    PDWORD64 R12;
    PDWORD64 R13;
    PDWORD64 R14;
    PDWORD64 R15;
};

union _union_63 {
    PDWORD64 IntegerContext[16];
    struct _struct_64 s;
};

struct _KNONVOLATILE_CONTEXT_POINTERS {
    union _union_61 u;
    union _union_63 u2;
};

typedef union _LARGE_INTEGER _LARGE_INTEGER, *P_LARGE_INTEGER;

typedef struct _struct_19 _struct_19, *P_struct_19;

typedef struct _struct_20 _struct_20, *P_struct_20;

struct _struct_20 {
    DWORD LowPart;
    LONG HighPart;
};

struct _struct_19 {
    DWORD LowPart;
    LONG HighPart;
};

union _LARGE_INTEGER {
    struct _struct_19 s;
    struct _struct_20 u;
    LONGLONG QuadPart;
};

typedef struct _OSVERSIONINFOA _OSVERSIONINFOA, *P_OSVERSIONINFOA;

struct _OSVERSIONINFOA {
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    CHAR szCSDVersion[128];
};

typedef struct _RUNTIME_FUNCTION _RUNTIME_FUNCTION, *P_RUNTIME_FUNCTION;

struct _RUNTIME_FUNCTION {
    DWORD BeginAddress;
    DWORD EndAddress;
    DWORD UnwindData;
};

typedef struct _UNWIND_HISTORY_TABLE _UNWIND_HISTORY_TABLE, *P_UNWIND_HISTORY_TABLE;

typedef struct _UNWIND_HISTORY_TABLE_ENTRY _UNWIND_HISTORY_TABLE_ENTRY, *P_UNWIND_HISTORY_TABLE_ENTRY;

typedef struct _UNWIND_HISTORY_TABLE_ENTRY UNWIND_HISTORY_TABLE_ENTRY;

typedef struct _RUNTIME_FUNCTION *PRUNTIME_FUNCTION;

struct _UNWIND_HISTORY_TABLE_ENTRY {
    DWORD64 ImageBase;
    PRUNTIME_FUNCTION FunctionEntry;
};

struct _UNWIND_HISTORY_TABLE {
    DWORD Count;
    BYTE LocalHint;
    BYTE GlobalHint;
    BYTE Search;
    BYTE Once;
    DWORD64 LowAddress;
    DWORD64 HighAddress;
    UNWIND_HISTORY_TABLE_ENTRY Entry[12];
};

typedef EXCEPTION_DISPOSITION (EXCEPTION_ROUTINE)(struct _EXCEPTION_RECORD *, PVOID, struct _CONTEXT *, PVOID);

typedef union _LARGE_INTEGER LARGE_INTEGER;

typedef CHAR *LPCSTR;

typedef WCHAR *LPCWSTR;

typedef struct _OSVERSIONINFOA *LPOSVERSIONINFOA;

typedef CHAR *LPSTR;

typedef EXCEPTION_ROUTINE *PEXCEPTION_ROUTINE;

typedef struct _KNONVOLATILE_CONTEXT_POINTERS *PKNONVOLATILE_CONTEXT_POINTERS;

typedef struct _UNWIND_HISTORY_TABLE *PUNWIND_HISTORY_TABLE;

typedef short SHORT;

typedef struct HRAWINPUT__ HRAWINPUT__, *PHRAWINPUT__;

typedef struct HRAWINPUT__ *HRAWINPUT;

struct HRAWINPUT__ {
    int unused;
};

typedef struct tagMSG tagMSG, *PtagMSG;

typedef struct tagMSG *LPMSG;

struct tagMSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
};

typedef struct tagMSG MSG;

typedef struct tagWNDCLASSA tagWNDCLASSA, *PtagWNDCLASSA;

typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);

struct tagWNDCLASSA {
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
};

typedef struct tagWNDCLASSA WNDCLASSA;

typedef ulonglong __uint64;

typedef struct _IMAGE_RUNTIME_FUNCTION_ENTRY _IMAGE_RUNTIME_FUNCTION_ENTRY, *P_IMAGE_RUNTIME_FUNCTION_ENTRY;

struct _IMAGE_RUNTIME_FUNCTION_ENTRY {
    ImageBaseOffset32 BeginAddress;
    ImageBaseOffset32 EndAddress;
    ImageBaseOffset32 UnwindInfoAddressOrData;
};

typedef struct Gauge Gauge, *PGauge;

struct Gauge {
    struct GUI base;
    float angleMin; /* Serialized as m_angle_min (default 0.0f) */
    float angleMax; /* Serialized as m_angle_max (default 1.0f) */
    float trem; /* Serialized as m_trem (default 0.4f; needle jitter) */
    float field4_0xe7c; /* Unserialized (default 1.0f; zeroed on CLOCK_HR/CLOCK_MIN, likely needle smoothing/damping */
};

typedef struct HGE_Impl HGE_Impl, *PHGE_Impl;

struct HGE_Impl { /* PlaceHolder Class Structure */
};


/* WARNING! conflicting data type names: /ObjectList - /auto_structs/ObjectList */

