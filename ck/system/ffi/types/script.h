typedef struct fallout_Object fallout_Object;

typedef struct fallout_Script {
    int sid;
    int field_4;

    union {
        struct {
            int built_tile;
            int radius;
        } sp;
        struct {
            int time;
        } tm;
    };

    unsigned int flags; // ScriptFlags
    int index;
    void* program; // Program*
    int ownerId;
    int localVarsOffset;
    int localVarsCount;
    int returnValue;

    int action;
    int fixedParam;
    fallout_Object* owner;
    fallout_Object* source;
    fallout_Object* target;
    int actionBeingUsed;
    int scriptOverrides;
    int field_48;
    int howMuch;
    int field_50;
    int procs[28]; // SCRIPT_PROC_COUNT
    int field_C4;
    int field_C8;
    int field_CC;
    int field_D0;
    int field_D4;
    int field_D8;
    int field_DC;

    fallout_Object* overriddenSelf;
} fallout_Script;
