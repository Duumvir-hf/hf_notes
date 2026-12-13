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
typedef struct Escadra Escadra, *PEscadra;

typedef struct Mark Mark, *PMark;

typedef struct SentinelList<ISerializable> SentinelList<ISerializable>, *PSentinelList<ISerializable>;

typedef struct Link Link, *PLink;

typedef struct Vec2 Vec2, *PVec2;

typedef struct EscadraName EscadraName, *PEscadraName;

typedef struct Node Node, *PNode;

typedef struct CVec<ISerializable> CVec<ISerializable>, *PCVec<ISerializable>;

typedef struct CVec<Link> CVec<Link>, *PCVec<Link>;

typedef struct DLL<ISerializable> DLL<ISerializable>, *PDLL<ISerializable>;

typedef struct LinkVFTABLE LinkVFTABLE, *PLinkVFTABLE;

typedef union Char16CharP Char16CharP, *PChar16CharP;

typedef struct ISerializable ISerializable, *PISerializable;

typedef struct DLL<Link> DLL<Link>, *PDLL<Link>;

typedef struct DLL<Node> DLL<Node>, *PDLL<Node>;

typedef struct DLL<Joint> DLL<Joint>, *PDLL<Joint>;

typedef struct ISerializableVFTABLE ISerializableVFTABLE, *PISerializableVFTABLE;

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

typedef struct Joint Joint, *PJoint;

typedef struct Property Property, *PProperty;

typedef struct PropertyVFTABLE PropertyVFTABLE, *PPropertyVFTABLE;

struct CVec<Link> { /* std::vector<Link> control block (24 bytes): begin, end, capacityEnd. Element stride is exactly sizeof(Link) = 24 because the Escadra vector destructor 0x1400052b0 advances with link + 1 over a Link and calls freeLinkMemory_ on every element before freeing [begin, capacityEnd). Split out from CVec<ISerializable>, whose elements are pointers, because Link elements are stored inline. */
    struct Link *begin; /* first inline Link of the owned allocation; elements are exactly 24 bytes because the destructor 0x1400052b0 advances with link + 1 over a Link and calls freeLinkMemory_ on each element. */
    struct Link *end; /* one past the last constructed Link. Escadra_CopyFrom 0x1400e5530 reallocs with (end - begin) / 0x18 as the element count. */
    struct Link *capacityEnd; /* one past the allocated capacity; the destructor frees [begin, capacityEnd) through the CRT operator delete. */
};

union Char16CharP {
    char array[16];
    char *ptr;
};

struct DLL<Node> {
    struct DLL<Node> *next;
    struct DLL<Node> *prev;
    struct Node *data;
};

struct Link { /* Non-owning native link header (24 bytes). Appears three times inside Node (master 0x80, unnamed 0x98, owner 0xB0) and as Link[4] at Profile+0x48; allocation size 0x18 is confirmed by __eh_vector_constructor_iterator_ in Profile::Profile 0x140289530 and by Link_InitDefault/Link_InitBaseFields call sites writing [rcx]=&LinkVFTABLE, [rcx+8]=0, [rcx+0x10]=0. */
    struct LinkVFTABLE *vfTable; /* LinkVFTABLE 0x140352310, one slot (Relink 0x140195010). Node::Relink 0x140280c70 calls (this->master).vfTable[0](&this->master, newNode); Frame_BuildLinkList 0x1400458c0 stores &LinkVFTABLE into a stack Link before Link_CopyConstructor 0x140194b80; the inline initialiser 0x140185530 writes it to every Link of Profile::links. */
    struct Node *node; /* Tracked Node, which may be the zero-offset base of a derived Body/Missile/Creature. SetLink 0x140194de0 is the only writer: it compares the old value, calls RemoveNodeLink/AddNodeLink to keep the node's own linkList (Node+0x50) consistent and stores the new pointer. Node::Relink 0x140280c70 checks (child->master).node == this. logdot/highfleet-rs calls this member target. */
    longlong id; /* Saved identifier: a copy of the tracked node's m_id (Node+0x78) taken by SetLink 0x140194de0 (this->id = this->node->m_id) and reset to 0 when the link is unbound. Node::SerializeHeader writes it as "m_master_id" from this+0x80 and as "m_owner_id" from this+0xB0; Node deserialize assigns master.id from m_master_id. logdot/highfleet-rs calls this member saved_id. */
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

struct Vec2 { /* Two 32-bit floats, 8 bytes. NOT 16: every accessor and copy is 8 bytes wide - Vec2_IsZero 0x1400188c0, Vec2_Add 0x140018a90, Vec2_Subtract 0x140018b40, Vec2_Scale 0x1400188f0, Vec2_DistanceSq 0x140028010, Vec2_DivScalar 0x14012ca00; Body_CopyWorldPositionTo 0x140048050 and Node_GetWorldPosition 0x140048b60 store/clear a single qword. */
    float x; /* serialized as m_position.x (key string 0x140352d40) and m_scale.x (0x140352ea8); Vec2_Add 0x140018a90 reads/writes float [0]. */
    float y; /* serialized as m_position.y (0x140352d50) and m_scale.y (0x140352eb8); read as float [1] by Vec2_IsZero 0x1400188c0 and Vec2_Add 0x140018a90. */
};

struct SentinelList<ISerializable> { /* Non-owning circular sentinel list header embedded inline (16 bytes: head cell pointer + element count), the game's SentinelList<T>. Proven on Profile.npcs/items: Profile::Profile 0x140289530 zeroes the pair, allocates a 0x18-byte sentinel through operator new, links it to itself (next = prev = self) and stores it at +0 while the count at +8 stays 0. The codec bound to those members (lProperty, vtable 0x140354b38, bound by serializeProfile_ 0x140297a60) walks the cells (next +0, prev +8, data +0x10) and keeps the element count at +8. The header does not own the elements; the sentinel's data word is never initialized. */
    struct DLL<ISerializable> *head; /* heap sentinel cell of the circular list; when the list is empty it is linked to itself and its data word is uninitialized */
    ulonglong count; /* element count excluding the sentinel; lProperty keeps it in step with the linked cells */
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

struct CVec<ISerializable> { /* Native three-pointer vector header (24 bytes: begin, end, capacity_end). This instance holds ISerializable pointers: Body::SerializeProperty 0x1400514d0 walks the header with an 8-byte stride, prints each element's m_code and calls the element's vtable Serialize. Used by Body.routs/slots/sprites and the six Profile object vectors. Same datatype as the former /auto_structs/ISerializableVec, renamed and recategorised by the NativeContainers pass: containers do not belong in /auto_structs (plan.md puts scalars there). */
    struct ISerializable **begin; /* first element slot of the owned allocation; the allocation is freed by the vector, the pointed-to objects are not owned */
    struct ISerializable **end; /* one past the last initialized element; the element count is (end - begin) / element size */
    struct ISerializable **capacity_end; /* one past the allocated capacity; reallocation grows through the game's own vector helpers */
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
    undefined field11_0x2a0[16]; /* Intrusive list header, head at 0x2a0 and count at 0x2a8, serialized as m_listLastLocations through the ListLinksProperty class (PTR_ListLinksProperty_ScalarDeletingDestructor_140354b60). Escadra_Constructor 0x1400e36a0 self-links a New(0x28) sentinel here, so the sentinel/cell shape is larger than SentinelList<ISerializable> and the element type is a Link; left untyped on purpose. Escadra_CopyFrom 0x1400e5530 frees the old header with the vector-style helper. */
    double lastRepairTime; /* serialized as lastRepairTime (DProperty at this+0x2b0). Zeroed by Escadra_InitBaseFields 0x1400f7ab0 as one qword. */
    struct Link body; /* Embedded Link whose node field (this+0x2c0) holds the escadra's Body: Escadra_ClearMapModeFields 0x1400f9170 and Escadra_ApplyMapModeFields 0x1400f92b0 load [this+0x2c0] and write Body scale fields at +0x564..+0x580, and Escadra_Destructor 0x1400e4cd0 destroys that object through its vtable +0x48. Not serialized (no .id registration), not re-linked by CopyFrom. */
    struct Vec2 targetPos; /* serialized as m_target_pos.x / m_target_pos.y (FProperties at this+0x2d0 and this+0x2d4). Escadra_ClearMapModeFields 0x1400f9170 copies Mark's position here with one 8-byte move. */
    struct Link target; /* serialized as m_target.id (I64Property at this+0x2e8). LinkVFTABLE installed by Escadra_Constructor 0x1400e36a0, re-linked by Escadra_CopyFrom 0x1400e5530 through ReassignLinkNode, freed by Escadra_Destructor 0x1400e4cd0; the node pointer is read as a sound source in Mark::Mark_UpdateIntel 0x140119140. */
    struct Vec2 targetBoomer; /* serialized as m_target_boomer.x / m_target_boomer.y (FProperties at this+0x2f0 and this+0x2f4). */
    int boomerAmount; /* serialized as m_boomer_amount (IProperty at this+0x2f8). */
    undefined field18_0x2fc[4]; /* Unidentified 4 bytes between m_boomer_amount and the m_last_city Link. */
    struct Link lastCity; /* serialized as m_last_city.id (I64Property at this+0x310). Third embedded Link, initialised/re-linked/freed like the others. */
    undefined field20_0x318[16]; /* Intrusive list header, head at 0x318 and count at 0x320, serialized as m_listSubtargets through the ListVectorsProperty class. Escadra_Constructor 0x1400e36a0 self-links a New(0x18) sentinel here; the elements are vectors, not serializable pointers, so the header is left untyped. */
    undefined field21_0x328[16]; /* Intrusive list header, head at 0x328 and count at 0x330, serialized as m_listTargets through the ListLinksProperty class. Escadra_Constructor 0x1400e36a0 self-links a New(0x28) sentinel here, so like m_listLastLocations it is a Link-element list and is left untyped. */
    struct Link inCity; /* serialized as m_incity.id (I64Property at this+0x348). Fourth embedded Link. */
    struct Link field23_0x350; /* Fifth embedded Link: Escadra_Constructor 0x1400e36a0 installs LinkVFTABLE at 0x350 and Escadra_Destructor 0x1400e4cd0 releases it, but nothing registers a serializer key for it and Escadra_CopyFrom 0x1400e5530 never re-links it, so its role is unknown. */
    float altitudeNeed; /* serialized as m_altitude_need (FProperty at this+0x368). Zeroed by Escadra_ClearMapModeFields 0x1400f9170 and set to 9000.0 by Escadra_ApplyMapModeFields 0x1400f92b0. */
    undefined field25_0x36c[4]; /* Unidentified 4 bytes: Escadra_InitBaseFields 0x1400f7ab0 zeroes the qword at 0x368, which covers this slot, but nothing else references it. */
    float altitudeAi; /* serialized as m_altitude_ai (FProperty at this+0x370). Default 0x460ca000 = 9000.0 from Escadra_InitBaseFields 0x1400f7ab0. */
    undefined field27_0x374[4]; /* Unidentified 4 bytes zeroed by Escadra_InitBaseFields 0x1400f7ab0 (`MOV dword [param_1+0x374],0`). */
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
    undefined field67_0x460[1]; /* Single unidentified byte at 0x460: Escadra_InitBaseFields 0x1400f7ab0 clears it with the word store at 0x460, which also clears enginesOn at 0x461, but no serializer key is bound here. */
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
    undefined field106_0x500[4]; /* Unidentified 4 bytes cleared by the qword store at 0x4fc in Escadra_InitBaseFields 0x1400f7ab0; no serializer key. */
    undefined field107_0x504[4]; /* Unidentified 4 bytes cleared immediately after by Escadra_InitBaseFields 0x1400f7ab0 (`MOV dword [param_1+0x504],0`). */
    float field108_0x508; /* Default FLT_MAX (0x7f7fffff) written by Escadra_InitBaseFields 0x1400f7ab0 at 0x508. No serializer key: hypothesis, an unused range ceiling (same FLT_MAX idiom as teleCraftMinRange). */
    undefined field109_0x50c[8]; /* Unidentified 8 bytes zeroed as a qword by Escadra_InitBaseFields 0x1400f7ab0 at 0x50c. */
    undefined field110_0x514[8]; /* Unidentified 8 bytes; Escadra_Constructor 0x1400e36a0 clears the qword at 0x514. */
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
    undefined field123_0x570[4]; /* Unidentified 4 bytes zeroed by the qword store at 0x56c in Escadra_InitBaseFields 0x1400f7ab0; no serializer key. */
    float field124_0x574; /* Default -FLT_MAX (0xff7fffff) from Escadra_InitBaseFields 0x1400f7ab0 at 0x574. No serializer key; hypothesis, the negative counterpart of the 0x508 FLT_MAX default. */
    float field125_0x578; /* Default -FLT_MAX at 0x578, same evidence as 0x574. */
    float field126_0x57c; /* Default -FLT_MAX at 0x57c, same evidence as 0x574. */
    struct CVec<Link> field127_0x580; /* First of six std::vector<Link> members: Escadra_Constructor 0x1400e36a0 clears the triple and Escadra_Destructor 0x1400e4cd0 releases 0x580, 0x598, 0x5b0, 0x5c8, 0x5e0 and 0x5f8 each through 0x1400052b0, a vector destructor that calls freeLinkMemory_ on every 0x18-byte element. No serializer key and no named consumer found yet, so the six slots stay unnamed. */
    struct CVec<Link> field128_0x598; /* Second std::vector<Link> (0x598..0x5b0); identical constructor/destructor evidence. */
    struct CVec<Link> field129_0x5b0; /* Third std::vector<Link> (0x5b0..0x5c8). */
    struct CVec<Link> field130_0x5c8; /* Fourth std::vector<Link> (0x5c8..0x5e0). */
    struct CVec<Link> field131_0x5e0; /* Fifth std::vector<Link> (0x5e0..0x5f8). */
    struct CVec<Link> field132_0x5f8; /* Sixth std::vector<Link> (0x5f8..0x610). */
    undefined field133_0x610[8]; /* Trailing 8 bytes of the 1560-byte allocation: Escadra_InitBaseFields 0x1400f7ab0 zeroes the qword at 0x610 and nothing else references it. */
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

struct PropertyVFTABLE {
    pointer field0_0x0;
    undefined *serialize; /* Virtual slot 1 (WriteField): writes the property's text line(s) to an output stream. Reached from ISerializable::Serialize 0x140190820, which calls [prop->vfTable+8](prop, stream) for every property in the object's DLL. Implementations: Serialize_WriteInt32Field 0x140190bb0 (iProperty slot 1), sProperty_SerializeString 0x140191130, VProperty::Serialize_ 0x1401912a0. Slot still typed as a raw pointer; a real function signature needs FunctionDefinition support. */
    undefined *readField; /* Virtual slot 2: parses the property's textual value into its bound storage. Reached from ISerializable::Deserialize 0x14018fa40, which calls [prop->vfTable+0x10](prop, name, value, owner) when the parsed member name matches this property's name. Implementations: iProperty_ReadField 0x14018ffb0 (atoi through the int* at this+0x30), sProperty_ReadField 0x1401905a0, VProperty::DeserializeDynamic 0x140190660. Was unnamed in saved layout. */
    undefined *clear; /* Virtual slot 3: discards the property's current contents at the start of a deserialize pass. Reached from ISerializable::Deserialize 0x14018fa40, which calls [prop->vfTable+0x18](prop) once for every property before any value is parsed. VProperty::Clear 0x140191e90 deletes the stored children and empties the vector; viProperty uses ListProperty_ResetValues 0x140191ef0; the scalar classes point this slot at _guard_check_icall 0x140005e70, an empty body. Replaces the unverified name Deserialize?. */
};

struct DLL<Link> {
    struct DLL<Link> *next;
    struct DLL<Link> *prev;
    struct Link *data;
};

struct DLL<ISerializable> { /* Circular doubly-linked list cell (24 bytes) carrying an ISerializable pointer. Same cell shape as every other DLL<T>; it is the sentinel/node type of SentinelList<ISerializable> (Profile.npcs/items), whose codec lProperty 0x140354b38 walks next/prev/data and destroys each element through its own deleting destructor. */
    struct DLL<ISerializable> *next;
    struct DLL<ISerializable> *prev;
    struct ISerializable *data;
};

struct LinkVFTABLE { /* Native vtable of /_Link/Link at 0x140352310. Exactly one virtual slot: 0x140352310 holds Relink 0x140195010 and 0x140352318 holds the RTTI pointer, which is why the next table (AADefenseVFTABLE) starts at 0x140352320. */
    pointer relink; /* Slot 0, Relink 0x140195010: dispatched as link->vfTable[0](link, newNode) by Node::Relink 0x140280c70 and Node_RelinkAndNotify 0x140104950. Saved as a raw pointer; typing it needs the deferred FunctionDefinition edit op. */
};

struct DLL<Property> {
    struct DLL<Property> *next;
    struct DLL<Property> *prev;
    struct Property *data;
};

struct DLL<Joint> { /* Circular doubly-linked list cell (24 bytes) carrying a Joint pointer. Node.joints (0x110) holds the head cell pointer and Node.jointNumber (0x118) the element count; Node::Relink 0x140280c70 walks the cells and calls each element's slot +0x40, Node_Destructor 0x14027f310 destroys and frees them. Same cell shape as every other DLL<T>, which is also what the reference layout calls a SentinelListNode. */
    struct DLL<Joint> *next;
    struct DLL<Joint> *prev;
    struct Joint *data;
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

