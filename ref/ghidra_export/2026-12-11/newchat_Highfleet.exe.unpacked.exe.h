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

typedef struct Node Node, *PNode;

typedef struct DLL<Link> DLL<Link>, *PDLL<Link>;

typedef struct DLL<Node> DLL<Node>, *PDLL<Node>;

typedef struct Link Link, *PLink;

typedef struct DLL<Joint> DLL<Joint>, *PDLL<Joint>;

typedef struct LinkVFTABLE LinkVFTABLE, *PLinkVFTABLE;

typedef struct Joint Joint, *PJoint;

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

struct LinkVFTABLE { /* Native vtable of /_Link/Link at 0x140352310. Exactly one virtual slot: 0x140352310 holds Relink 0x140195010 and 0x140352318 holds the RTTI pointer, which is why the next table (AADefenseVFTABLE) starts at 0x140352320. */
    pointer relink; /* Slot 0, Relink 0x140195010: dispatched as link->vfTable[0](link, newNode) by Node::Relink 0x140280c70 and Node_RelinkAndNotify 0x140104950. Saved as a raw pointer; typing it needs the deferred FunctionDefinition edit op. */
};

struct DLL<Joint> { /* Circular doubly-linked list cell (24 bytes) carrying a Joint pointer. Node.joints (0x110) holds the head cell pointer and Node.jointNumber (0x118) the element count; Node::Relink 0x140280c70 walks the cells and calls each element's slot +0x40, Node_Destructor 0x14027f310 destroys and frees them. Same cell shape as every other DLL<T>, which is also what the reference layout calls a SentinelListNode. */
    struct DLL<Joint> *next;
    struct DLL<Joint> *prev;
    struct Joint *data;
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

typedef struct Body Body, *PBody;

typedef struct b2Fixture b2Fixture, *Pb2Fixture;

typedef struct b2Body b2Body, *Pb2Body;

typedef struct Vec2 Vec2, *PVec2;

typedef struct CVec<ISerializable> CVec<ISerializable>, *PCVec<ISerializable>;

typedef struct CVec<int> CVec<int>, *PCVec<int>;

typedef struct CVec<float> CVec<float>, *PCVec<float>;

typedef struct Sprite Sprite, *PSprite;

typedef struct AircraftLogic AircraftLogic, *PAircraftLogic;

typedef struct b2Shape b2Shape, *Pb2Shape;

typedef struct b2FixtureProxy b2FixtureProxy, *Pb2FixtureProxy;

typedef struct b2Filter b2Filter, *Pb2Filter;

typedef struct b2World b2World, *Pb2World;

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
    byte field38_0x135; /* Second flag byte: set to 1 by the same word store at 0x134 (createSprite_ 0x1402dfc60) and copied by Sprite_CopyFrom 0x1402de080, but it has no serializer key, so the name and meaning are unknown. */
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

struct b2Shape { /* Abstract Box2D shape base: the polymorphic target of b2Fixture.m_shape (fixture+0x18). Length 0x10 is exact rather than a lower bound: m_type and m_radius fill 0x08..0x10, and both concrete subclasses put their first own member at +0x10 (b2PolygonShape.m_centroid, copied from source+0x10 by b2PolygonShape_Clone 0x140318a00; b2CircleShape.m_p, read at +0x10/+0x14 by b2CollideCircles 0x140330f30), so the base cannot be larger either. It is never allocated on its own - its vtable 0x140352998 has Thunk_PureCall 0x1403365ac in slots 1..6. Modelled subclasses: b2PolygonShape (0xa0) and b2CircleShape (0x18). Not modelled here: b2EdgeShape (0x38, b2EdgeShape_Clone 0x140333b80) and b2ChainShape (0x30, the type-3 free size in b2Fixture_Destroy). */
    void *vfTable; /* 7-slot vtable. Abstract base table 0x140352998: slot 0 = 0x140018bd0 (destructor), slots 1..6 = Thunk_PureCall 0x1403365ac. Concrete polygon table 0x1403529d8 (installed by b2PolygonShape_Clone 0x140318a1c and by the stack shape in Body_CreateFixture 0x14004b66x): slot 0 = 0x140018ba0, 1 = 0x140318a00 Clone, 2 = 0x1403198c0 GetChildCount, 3 = 0x140319bc0 TestPoint, 4 = 0x1403198d0 RayCast, 5 = 0x140318b20 ComputeAABB, 6 = 0x140319180 ComputeMass. Slot numbers are confirmed by the call sites: +8 Clone (b2Fixture_Create), +0x10 GetChildCount and +0x28 ComputeAABB (b2Fixture_CreateProxies), +0x18 TestPoint (Body_TestPoint), slot 0 destructor (b2Fixture_Destroy). 0x1403529d8 is b2PolygonShape by RTTI: its CompleteObjectLocator 0x140379a18 names .?AVb2PolygonShape@@. */
    enum b2ShapeType m_type; /* Shape kind. b2Fixture_Destroy 0x140320cb0 reads it as an int at +8 and frees 0x18 / 0x38 / 0xa0 / 0x30 for 0 / 1 / 2 / 3; b2PolygonShape_Clone 0x140318a2a stores 2, b2EdgeShape_Clone 0x140333bb8 stores 1; b2Contact_Create 0x140325b94+ indexes its 4x4 contact factory table by (typeB*4 + typeA), where index 0 is circle+circle and index 10 is polygon+polygon. */
    float m_radius; /* Collision margin. b2PolygonShape_Clone stores 0x3c23d70a (0.01f) here and copies it from source+0xc; b2PolygonShape_ComputeAABB adds it to all four box sides; b2CollideCircles sums the two shapes' +0xc values. */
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
    undefined field104_0x418[192]; /* Repo hole unknown_0418h (0x418..0x4D8), 192 bytes. Never serialized and not copied by copyOverBody 0x140017e70. No member boundaries established. */
    struct Link logicL1Saved; /* serialized as m_logic_l1_saved: a native Link (24 bytes at 0x4D8) whose id member serializes as m_logic_l1_saved.id at +0x4E8 (SerializeHeader 0x14004f010). The previous layout kept only an undefined8 here. */
    struct CVec<int> logicEditor; /* serialized as m_logic_editor. CVec<int> at 0x4F0/0x4F8/0x500: copyOverBody 0x140017e70 runs VectorStride4_InsertRange on it, i.e. 4-byte elements. Retyped from undefined[24] by the struct-database audit. */
    struct CVec<float> sectors; /* serialized as m_sectors. CVec<float> at 0x508/0x510/0x518 (VectorStride4_InsertRange in copyOverBody 0x140017e70). Retyped from undefined[24] by the struct-database audit. */
    undefined field108_0x520[648]; /* Repo hole unknown_0520h (0x520..0x7A8), 648 bytes - the largest unknown region. Live state, not padding: Body_Constructor zeroes qwords at 0x744/0x748/0x750/0x758/0x760, writes eight NaN floats at 0x768..0x788, qwords at 0x788/0x790/0x798 and a dword at 0x7A0; Part_Tick reads 4-byte values at +0x52C, +0x534 and +0x53C. Not serialized. */
    int count; /* serialized as m_count; SerializeHeader 0x14004f010 reads int [this+0x7A8] */
    byte isLoot; /* serialized as is_loot; raw flag byte, not a bool. */
    byte isBlueprint; /* serialized as is_blueprint; raw flag byte, not a bool. */
    undefined field112_0x7ae[1]; /* Repo hole unknown_07aeh (single byte). */
    byte isWheel; /* serialized as is_wheel; raw flag byte, not a bool. */
    byte isLeg; /* serialized as is_leg; raw flag byte, not a bool. */
    undefined field115_0x7b1[71]; /* Repo hole unknown_07b1h (0x7B1..0x7F8). Live state: Body_Constructor initialises two 32-byte EscadraString objects at 0x7B8 and 0x7D8 (SBO byte zeroed at +0x10's neighbour, length 0 at 0x7C8/0x7E8, capacity 0xf at 0x7D0/0x7F0). Candidate split into two EscadraName fields; left raw because no name or key is known. */
    double mdl_fuel; /* serialized as m_mdl_fuel; read as double [this+0x7F8] (SerializeHeader 0x14004f010). Keep the game's own m_mdl_* spelling for this family. */
    float mdl_fss; /* serialized as m_mdl_fss; SerializeHeader 0x14004f010 reads float [this+0x800] */
    int mdl_crew; /* serialized as m_mdl_crew; SerializeHeader 0x14004f010 reads int [this+0x804] */
    int mdl_side; /* serialized as m_mdl_side; SerializeHeader 0x14004f010 reads int [this+0x808] */
    undefined field120_0x80c[44]; /* Repo hole unknown_080ch (0x80C..0x838). Live state: Part_Tick reads 4-byte values at +0x80C, +0x81C, +0x82C and +0x834. */
    float mdl_pump; /* serialized as m_mdl_pump; SerializeHeader 0x14004f010 reads float [this+0x838] */
    float mdl_turbine; /* serialized as m_mdl_turbine; SerializeHeader 0x14004f010 reads float [this+0x83C] */
    undefined field123_0x840[8]; /* Repo hole unknown_0840h (0x840..0x848). The saved layout kept only 4 bytes here, which adds another 4-byte loss to the size error. */
    float mdl_covered; /* serialized as m_mdl_covered; SerializeHeader 0x14004f010 reads float [this+0x848] */
    int weaponType; /* serialized as m_weapon_type; SerializeHeader 0x14004f010 reads int [this+0x84c] */
    int weaponAmmo; /* serialized as m_weapon_ammo; SerializeHeader 0x14004f010 reads int [this+0x850] */
    int weaponAmmoExtra; /* serialized as m_weapon_ammo_extra; SerializeHeader 0x14004f010 reads int [this+0x854] */
    int weaponAmmoAmount; /* serialized as m_weapon_ammo_amount; SerializeHeader 0x14004f010 reads int [this+0x858] */
    int weaponAmmoExtraAmount; /* serialized as m_weapon_ammo_extra_amount; SerializeHeader 0x14004f010 reads int [this+0x85c] */
    undefined field130_0x860[23]; /* Repo hole unknown_0860h (0x860..0x877). Live state: Part_Tick reads 4-byte values at +0x864, +0x86C and +0x874. */
    byte rescueExplosive; /* serialized as m_rescue_explosive; raw flag byte, not a bool. */
    byte rescueFlameable; /* serialized as m_rescue_flameable; raw flag byte, not a bool. */
    byte rescueRadioactive; /* serialized as m_rescue_radioactive; raw flag byte, not a bool. */
    byte rescueToxic; /* serialized as m_rescue_toxic; raw flag byte, not a bool. */
    byte rescueScare; /* serialized as m_rescue_scare; raw flag byte, not a bool. */
    undefined field136_0x87c[8]; /* Repo hole unknown_087ch (0x87C..0x884). Body_Constructor zeroes exactly one qword here, which agrees with the 8-byte extent before isCRTScreen at 0x884. */
    byte isCrtScreen; /* serialized as isCRTScreen; raw flag byte emitted as 'true'. */
    undefined field138_0x885[3]; /* Repo hole unknown_0885h (0x885..0x888). */
    int repairType; /* serialized as repairType; SerializeHeader 0x14004f010 reads int [this+0x888] */
    int repairPos; /* serialized as repairPos; SerializeHeader 0x14004f010 reads int [this+0x88C] */
    byte craftActivated; /* serialized as craftActivated; raw flag byte emitted as 'true'. */
    undefined field142_0x891[39]; /* Repo hole unknown_0891h (0x891..0x8B8), 39 bytes. Live state: Body_Constructor zeroes a vector-like triple at 0x898/0x8A0/0x8A8. The saved layout kept only 3 bytes here, losing 36 of the 56 bytes by which its length is short - this is why every member from m_mask (0x8B8) onward is 56 bytes early in the saved composite. */
    struct Sprite *mask; /* serialized as m_mask. copyOverBody 0x140017e70 deep-copies it with New(0x1A8) + Sprite_CopyConstructor, so the pointee is a Sprite (424 bytes) rather than the plain ISerializable the reference layout lists. HYPOTHESIS: always a Sprite - only Sprite_CopyConstructor was observed. */
    struct CVec<ISerializable> sprites; /* serialized as m_sprites. CVec<ISerializable> at 0x8C0/0x8C8/0x8D0: Body_Constructor zeroes the three words and SerializeHeader 0x14004f010 derives the count from (end-begin)/8. The old DLL<Sprite> type had the same size but the wrong member order (next/prev/data instead of begin/end/capacity). Retyped from undefined[24] by the struct-database audit. */
    int stage; /* serialized as m_stage; SerializeHeader 0x14004f010 reads int [this+0x8D8] */
    undefined field146_0x8dc[16]; /* Repo hole unknown_08dch (0x8DC..0x8EC). Body_Constructor zeroes one qword at 0x8E0. */
    byte meshRender; /* serialized as m_mesh_render; raw flag byte emitted as 'true'. */
    undefined field148_0x8ed[3]; /* Repo hole unknown_08edh (0x8ED..0x8F0). */
    uint meshColor; /* serialized as m_mesh_color; read as uint [this+0x8F0], omitted while it equals the default 0xFF000000 (ARGB). */
    byte maskMesh; /* serialized as m_mask_mesh; raw flag byte emitted as 'true'. */
    undefined field151_0x8f5[3]; /* Repo hole unknown_08f5h (0x8F5..0x8F8). */
    float opacity; /* serialized as m_opacity; SerializeHeader 0x14004f010 reads float [this+0x8F8] */
    undefined field153_0x8fc[16]; /* Repo hole unknown_08fch (0x8FC..0x90C). Live state: copyOverBody 0x140017e70 copies two separate qwords at 0x8FC and 0x904, so the range holds two 8-byte values. */
    float z; /* serialized as m_z; SerializeHeader 0x14004f010 reads float [this+0x90C] */
    undefined field155_0x910[4]; /* Repo hole unknown_0910h (0x910..0x914). */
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
    undefined field166_0x92a[2]; /* Repo hole unknown_092ah (0x92A..0x92C). */
    float lightPow; /* serialized as m_light_pow; SerializeHeader 0x14004f010 reads float [this+0x92C] */
    float lightShiftX; /* serialized as m_light_shift.x; SerializeHeader 0x14004f010 reads float [this+0x930]; copied as an 8-byte pair */
    float lightShiftY; /* serialized as m_light_shift.y; SerializeHeader 0x14004f010 reads float [this+0x934] */
    float lightDirX; /* serialized as m_light_dir.x; SerializeHeader 0x14004f010 reads float [this+0x938]; copied as an 8-byte pair */
    float lightDirY; /* serialized as m_light_dir.y; SerializeHeader 0x14004f010 reads float [this+0x93C] */
    float lightDirectional; /* serialized as m_light_directional; SerializeHeader 0x14004f010 reads float [this+0x940] */
    float shadow; /* serialized as m_shadow; SerializeHeader 0x14004f010 reads float [this+0x944] */
    byte field174_0x948; /* Flag byte at the head of the 0x948 sub-record. Body initialisation (setCertainBodyFloatVals 0x140049570) clears it. Five shell-flash creations set it to 1 immediately after CreateShell_(..., kind -1): FireShell 0x1400300d0, Projectile_ExplodeAndCluster 0x140032fb0, the light-flash spawner 0x14002bb50, Weapon_FlakInterceptScan 0x14002f480 and FX_SpawnExplosionDebris 0x1401c7270. Every access found is one byte wide - mov byte stores, cmp byte ptr [x+0x948],0 tests at 0x140034147 and 0x140034cf6, a cmp byte ptr [x+0x948],bl test in handleAmmoInBattle? 0x14004bed0, and &body->0x948 passed on as a sub-record base. The meaning is not proven; it is not established as a bool. */
    undefined field175_0x949;
    undefined field176_0x94a;
    undefined field177_0x94b;
    undefined field178_0x94c;
    undefined field179_0x94d;
    undefined field180_0x94e;
    undefined field181_0x94f;
    undefined field182_0x950;
    undefined field183_0x951;
    undefined field184_0x952;
    undefined field185_0x953;
    undefined field186_0x954;
    undefined field187_0x955;
    undefined field188_0x956;
    undefined field189_0x957;
    undefined field190_0x958;
    undefined field191_0x959;
    undefined field192_0x95a;
    undefined field193_0x95b;
    struct Vec2 screenPos;
    undefined field195_0x964;
    undefined field196_0x965;
    undefined field197_0x966;
    undefined field198_0x967;
    undefined field199_0x968;
    undefined field200_0x969;
    undefined field201_0x96a;
    undefined field202_0x96b;
    undefined field203_0x96c;
    undefined field204_0x96d;
    undefined field205_0x96e;
    undefined field206_0x96f;
    undefined field207_0x970;
    undefined field208_0x971;
    undefined field209_0x972;
    undefined field210_0x973;
    undefined field211_0x974;
    undefined field212_0x975;
    undefined field213_0x976;
    undefined field214_0x977;
    undefined field215_0x978;
    undefined field216_0x979;
    undefined field217_0x97a;
    undefined field218_0x97b;
    undefined field219_0x97c;
    undefined field220_0x97d;
    undefined field221_0x97e;
    undefined field222_0x97f;
    undefined field223_0x980;
    undefined field224_0x981;
    undefined field225_0x982;
    undefined field226_0x983;
    undefined field227_0x984;
    undefined field228_0x985;
    undefined field229_0x986;
    undefined field230_0x987;
    undefined field231_0x988;
    undefined field232_0x989;
    undefined field233_0x98a;
    undefined field234_0x98b;
    float computedOpacity;
    undefined field236_0x990;
    undefined field237_0x991;
    undefined field238_0x992;
    undefined field239_0x993;
    undefined field240_0x994;
    undefined field241_0x995;
    undefined field242_0x996;
    undefined field243_0x997;
    undefined field244_0x998;
    undefined field245_0x999;
    undefined field246_0x99a;
    undefined field247_0x99b;
    undefined field248_0x99c;
    undefined field249_0x99d;
    undefined field250_0x99e;
    undefined field251_0x99f;
    undefined field252_0x9a0;
    undefined field253_0x9a1;
    undefined field254_0x9a2;
    undefined field255_0x9a3;
    undefined field256_0x9a4;
    undefined field257_0x9a5;
    undefined field258_0x9a6;
    undefined field259_0x9a7;
    undefined field260_0x9a8;
    undefined field261_0x9a9;
    undefined field262_0x9aa;
    undefined field263_0x9ab;
    undefined field264_0x9ac;
    undefined field265_0x9ad;
    undefined field266_0x9ae;
    undefined field267_0x9af;
    ulonglong floorType; /* serialized as m_floor_type; read as __uint64 [this+0x9B0]. */
    int floor; /* serialized as m_floor; SerializeHeader 0x14004f010 reads int [this+0x9B8] */
    int tileGroup; /* serialized as m_tile_group; SerializeHeader 0x14004f010 reads int [this+0x9BC] */
    int tileScript; /* serialized as m_tile_script; SerializeHeader 0x14004f010 reads int [this+0x9C0] (renamed from the 'titleScript' typo) */
    undefined field272_0x9c4[60]; /* Repo hole unknown_09c4h (0x9C4..0xA00). Live state: Body_Constructor stores &LinkVFTABLE at 0x9C8 and 0x9E8 and zeroes 0x9D0/0x9D8/0x9F0/0x9F8, i.e. two Link-shaped 24-byte objects (vfTable,node,id) at 0x9C8 and 0x9E8. Left raw because their identity is unconfirmed (no serializer key names them). */
    float lightColorR; /* serialized as m_light_color.r; SerializeHeader 0x14004f010 reads float [this+0xA00] */
    float lightColorG; /* serialized as m_light_color.g; SerializeHeader 0x14004f010 reads float [this+0xA04] */
    float lightColorB; /* serialized as m_light_color.b; SerializeHeader 0x14004f010 reads float [this+0xA08] */
    float lightColorA; /* Alpha of the light colour. The four floats 0xA00..0xA0C are written as one 16-byte MOVUPS from a stack {r,g,b,a}: FireShell 0x1400300d0 builds {1.0, 0.9843137, 0.8235294, 1.0}, and 0x14002bb50, 0x14004c7f0-region light-flash code and FX_SpawnExplosionDebris 0x1401c7270 do the same. handleAmmoInBattle? 0x14004bed0 packs it as the most significant byte, ((a*0x100 + r)*0x100 + g)*0x100 + b, for setSpriteFields, which is what fixes it as the alpha. copyOverBody 0x140017e70 copies it as one dword together with lightColorR/G/B. Every observed writer stores 1.0. SerializeHeader 0x14004f010 emits only r, g and b, so this component is never serialized - that omission is why an earlier pass rejected the lightColorA name; the 16-byte store and the ARGB packing settle it. */
    float lightFade; /* serialized as m_light_fade; SerializeHeader 0x14004f010 reads float [this+0xA10] */
    float ambient; /* serialized as m_ambient; SerializeHeader 0x14004f010 reads float [this+0xA14] */
    float tgPrice; /* serialized as m_tg_price; SerializeHeader 0x14004f010 reads float [this+0xA18] */
    undefined field280_0xa1c[4]; /* Repo hole unknown_0a1ch (0xA1C..0xA20). */
    struct AircraftLogic *aircraftLogic; /* serialized as aircraftLogic. copyOverBody 0x140017e70 allocates New(0x1B0) and runs the AircraftLogic constructor on it, so the pointee is an AircraftLogic (432 bytes); type it concretely instead of the reference layout's ISerializable *. */
    float edRotate; /* serialized as m_ed_rotate; SerializeHeader 0x14004f010 reads float [this+0xA28] */
    undefined field283_0xa2c[8]; /* Repo hole unknown_0a2ch (0xA2C..0xA34). Body_Constructor zeroes exactly one qword here, matching the 8-byte extent before m_help_index. */
    int helpIndex; /* serialized as m_help_index; SerializeHeader 0x14004f010 reads int [this+0xA34] (renamed from the 'helpInex' typo) */
    byte focusable; /* serialized as m_focusable; raw flag byte emitted as 'true'. */
    byte dragable; /* serialized as m_dragable; raw flag byte emitted as 'true'. */
    byte slideable; /* serialized as m_slideable; raw flag byte emitted as 'true'. */
    byte wheelable; /* serialized as m_wheelable; raw flag byte emitted as 'true'. */
    byte selectable; /* serialized as m_selectable; raw flag byte emitted as 'true'. */
    byte deletable; /* serialized as m_deletable; raw flag byte emitted as 'true'. */
    undefined field291_0xa3e[2]; /* Repo hole unknown_0a3eh (0xA3E..0xA40), the last two bytes of the 0xA40 allocation. Nothing reads or copies them. */
};

typedef struct GUI GUI, *PGUI;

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
    struct EscadraName unknown_0e18h; /* Type proven, meaning unknown: both constructors SSO-initialise it (param_1[0x1C3]/[0x1C5]/[0x1C6]) and initializeGuiProperties copies "" into it (@0x14015fe1a). No property binds it. The reference layout treats 0xE14..0xE38 as unknown_0e14h. */
    byte alarmBacksound; /* Serialized as m_alarm_backsound (BProperty @0x140161348 binds this+0xE38). Default 0 (@0x14015fe1f). */
    undefined field77_0xe39[3]; /* Never written by either function; padding before m_alarm_volume at 0xE3C. */
    float alarmVolume; /* Serialized as m_alarm_volume (FProperty @0x1401612e9 binds this+0xE3C). Default 20.0f (@0x14015fe2f). */
    float alarmSpeed; /* Serialized as m_alarm_speed (FProperty @0x14016128a binds this+0xE40). Default 1.0f (@0x14015fe25). */
    undefined field80_0xe44[12]; /* Zeroed by MOV dword [RDI+0xE44] and MOV qword [RDI+0xE48] (@0x14015fe39, @0x14015fe3f); no property. Reference hole unknown_0e44h. */
    uint alarmColor; /* Serialized as m_alarm_color through the unsigned integer codec (UiProperty @0x1401613a5 binds this+0xE50). Default 0x00FFFFFF @0x14015fe46. */
    float alarmScale; /* Serialized as m_alarm_scale (FProperty @0x140161408 binds this+0xE54). Default 1.0f via the qword store at 0xE54 (@0x14015fe50), which also clears radiogramCodes[0]. */
    int radiogramCodes[4]; /* Serialized member-wise as radiogramData.codes[0..3]: four IProperty registrations (@0x140161467, @0x1401614c3, @0x14016151f, @0x14016157b) bind 0xE58/0xE5C/0xE60/0xE64. Zeroed by the stores @0x14015fe50, @0x14015fe62 and @0x14015fe69. */
    int radiogramLanguage; /* Serialized as radiogramData.language (IProperty @0x1401615d7 binds this+0xE68). Default 2 (@0x14015fe6f). */
    undefined field85_0xe6c[4]; /* Never written by either function; the last 4 bytes of the New(0xe70) allocation. */
};

typedef struct Profiler_Node Profiler_Node, *PProfiler_Node;

typedef struct CVec<undefined8> CVec<undefined8>, *PCVec<undefined8>;

struct CVec<undefined8> { /* Vector header whose element is an anonymous 8-byte blob. Used where one ICF-folded address serves every pointer-sized instantiation: the element meaning differs per caller, the width does not. */
    undefined8 *begin;
    undefined8 *end;
    undefined8 *capacityEnd;
};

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

