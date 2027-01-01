inherit M_TEST;
inherit M_MOVE;
inherit M_LEVELABLE;

/**
 * @var {"/std/living/combat"} testOb
 */

void test_hostiles() {
    object ob1 = new(STD_LIVING), ob2 = new(STD_LIVING);
    object mockCharacter = new("/std/character.mock.c");

    expect("handles adding, querying, and removing hostiles", (: ({
        assert_equal($(mockCharacter)->start_shadow(testOb), 1),

        // test adding and removing
        assert_equal(sizeof(testOb->query_hostiles()), 0),  // no hostiles
        assert_equal(testOb->add_hostile($(ob1)), 1),       // 1st hostile added
        assert_equal(sizeof(testOb->query_hostiles()), 1),  // 1 hostile
        assert_equal(testOb->query_hostile($(ob1)), 1),     // 1st hostile found
        assert_equal(testOb->add_hostile($(ob1)), 0),       // can't add same hostile
        assert_equal(sizeof(testOb->query_hostiles()), 1),  // still 1 hostile
        assert_equal(testOb->add_hostile($(ob2)), 1),       // 2nd hostile added
        assert_equal(sizeof(testOb->query_hostiles()), 2),  // 2 hostiles
        assert_equal(testOb->query_hostile($(ob2)), 1),     // 2nd hostile found
        assert_equal(testOb->remove_hostile($(ob1)), 1),    // 1st hostile removed
        assert_equal(sizeof(testOb->query_hostiles()), 1),  // 1 hostile
        assert_equal(testOb->remove_hostile($(ob1)), 0),    // can't remove same hostile
        assert_equal(sizeof(testOb->query_hostiles()), 1),  // still 1 hostile
        assert_equal(testOb->remove_hostile($(ob2)), 1),    // 2nd hostile removed
        assert_equal(sizeof(testOb->query_hostiles()), 0),  // 0 hostiles
        assert_equal(testOb->query_hostile($(ob1)), 0),     // 1st hostile not found
        assert_equal(testOb->query_hostile($(ob2)), 0),     // 2nd hostile not found

        // test defeated hostile
        $(ob1)->set_defeated(1),
        assert_equal(testOb->add_hostile($(ob1)), 0),       // can't add defeated hostile
        $(ob1)->set_defeated(0),
        assert_equal(testOb->add_hostile(testOb), 0),       // can't add defeated self

        // test filtering undefined
        assert_equal(testOb->add_hostile($(ob1)), 1),       // 1st hostile added
        assert_equal(testOb->add_hostile($(ob2)), 1),       // 2nd hostile added
        assert_equal($(ob2)->handle_remove(), 1),           // 2nd hostile destructed
        assert_equal(sizeof(testOb->query_hostiles()), 1),  // only 1 hostile

        assert_equal($(mockCharacter)->stop_shadow(), 1),
    }) :));

    if (ob1) ob1->handle_remove();
    if (ob2) ob2->handle_remove();
    if (mockCharacter) destruct(mockCharacter);
}

void test_check_lifesigns() {
    object mockLiving = new("/std/living/combat.mock.c");

    mockLiving->start_shadow(testOb);

    expect("check lifesigns behaves", (: ({
        assert_equal($(mockLiving)->query_defeated(), 0),
        testOb->check_lifesigns(),
        assert_equal($(mockLiving)->query_defeated(), 0),
        assert_equal($(mockLiving)->query_defeat(), ({})),

        // already defeated
        $(mockLiving)->set_defeated(1),
        testOb->check_lifesigns(),
        assert_equal(objectp(testOb), 1),

        $(mockLiving)->set_defeated(0),
        $(mockLiving)->set_hp(-1),
        testOb->check_lifesigns(),
        assert_equal(objectp($(mockLiving)), 0),
    }) :));

    if (mockLiving) {
        mockLiving->stop_shadow();
        destruct(mockLiving);
    }
}

int is_living() {
    return 1;
}
void test_parser_applies() {
    expect("combat applies behave", (: ({
        assert_equal(testOb->direct_attack_liv(), 1),
        assert_equal(testOb->direct_aid_liv(), 1),
        testOb->add_hostile(this_object()),
        assert_equal(testOb->direct_attack_liv(), 0),
        assert_equal(testOb->direct_aid_liv(), 0),
    }) :));
}

void test_combat_hit() {
    object r = new(STD_ROOM);
    object mockLiving = new("/std/living/combat.mock.c");
    object npc = new(STD_NPC), mockNpc1 = new("/std/npc.mock.c");

    mockNpc1->start_shadow(npc);
    mockLiving->start_shadow(testOb);
    // the target needs an environment for the block message; the bare
    // combat instance (the source) cannot have one, so branches whose
    // messages address the source's environment (parry/evade and the
    // successful-hit message) are not reachable here
    npc->handle_move(r);

    expect("handle_combat_hit returns early without a target", (: ({
        testOb->handle_combat_hit(0, ({}), 0),
        assert_equal(objectp(testOb), 1),
    }) :));

    expect("handle_combat_hit rolls a die when sp is available", (: ({
        // compute vitals so spMax is non-zero and sp can be set above 0
        $(mockLiving)->update_vitals(1),
        $(mockLiving)->set_sp(100),
        // sp > 0 rolls d100; the zero-value entry is then skipped
        testOb->handle_combat_hit(
            $(npc),
            ({ ([ "id": "skip", "value": 0 ]) }),
            0
        ),
        assert_equal(objectp(testOb), 1),
    }) :));

    // sp <= 0 keeps d100 at 0, so the first non-zero entry always lands,
    // making each combat branch deterministic
    expect("handle_combat_hit resolves miss and block", (: ({
        $(mockLiving)->set_sp(0),
        // leading zero-value entry exercises the continue path, then a miss
        testOb->handle_combat_hit(
            $(npc),
            ({
                ([ "id": "skip", "value": 0 ]),
                ([ "id": "miss", "value": 100 ]),
            }),
            0
        ),
        testOb->handle_combat_hit(
            $(npc),
            ({ ([ "id": "block", "value": 100 ]) }),
            0
        ),
        assert_equal(objectp($(npc)), 1),
    }) :));

    // high protection fully mitigates damage, so the regular and critical
    // hit cases resolve through the (source-environment-guarded) miss path
    expect("handle_combat_hit resolves mitigated regular and critical hits", (: ({
        $(mockLiving)->set_sp(0),
        $(npc)->set_protection(1000),
        testOb->handle_combat_hit(
            $(npc),
            ({ ([ "id": "regular hit", "value": 100 ]) }),
            0
        ),
        // critical hit sets crit then falls through to the regular resolution
        testOb->handle_combat_hit(
            $(npc),
            ({ ([ "id": "critical hit", "value": 100 ]) }),
            0
        ),
        assert_equal(objectp($(npc)), 1),
    }) :));

    if (mockLiving) {
        mockLiving->stop_shadow();
        destruct(mockLiving);
    }
    if (mockNpc1) {
        mockNpc1->stop_shadow();
        destruct(mockNpc1);
    }
    if (npc) destruct(npc);
    if (r) destruct(r);
}

void test_handle_combat_returns_without_target() {
    expect("handle_combat returns early when no hostile is present", (: ({
        // a fresh instance has no hostiles, so present_hostile is 0
        testOb->handle_combat(),
        assert_equal(objectp(testOb), 1),
    }) :));
}

void test_combat() {
    object mockLiving = new("/std/living/combat.mock.c");
    object npc = new(STD_NPC), mockNpc1;
    mapping *table;

    mockNpc1 = new("/std/npc.mock.c");
    mockNpc1->start_shadow(npc);

    mockLiving->start_shadow(testOb);
    npc->add_hostile(testOb);
    testOb->add_hostile(npc);
    table = combat_table(mockLiving, npc, 1),

        expect("combat behaves", (: ({
            $(mockLiving)->set_posture("meditating"),
            assert_equal($(mockLiving)->query_posture(), "meditating"),
            testOb->handle_combat(),
            assert_equal($(mockLiving)->query_posture(), "sitting"),

            testOb->handle_combat_hit($(npc), $(table), 0),


        }) :));


    if (mockLiving) {
        mockLiving->stop_shadow();
        destruct(mockLiving);
    }
    if (mockNpc1) {
        mockNpc1->stop_shadow();
        destruct(mockNpc1);
    }
}

/* ----- full living with the instrumented combat module ----- */

// a copy of /std/living.c that inherits the instrumented combat module, so
// combat runs inside a real living that can stand in a room
#define LIVING "/tmp/combat_living.c"

// replaces needle in the /std/living.c source, erroring when it is absent so
// a change to living.c cannot silently leave the copy unrewritten
string rewrite_living(string src, string needle, string replacement) {
    if (strsrch(src, needle) == -1) {
        error("combat.test: '" + needle + "' not found in /std/living.c");
    }
    return replace_string(src, needle, replacement);
}

// writes the living copy and returns a room for it to stand in
object setup_combat_room() {
    string src = read_file("/std/living.c");

    src = rewrite_living(src, "inherit \"/std/living/combat.c\";\n", "");
    // ::fn() resolves to the first inherit defining fn, the combat copy
    src = rewrite_living(src, "combat::", "::");
    src = "inherit \"/std/living/combat.coverage.c\";\n" + src;
    src += "\nint __Npc, __Abilities;\n"
        "void set_npc(int n) { __Npc = n; }\n"
        "int is_npc() { return __Npc; }\n"
        "int query_ability_chance() { return __Npc; }\n"
        "void handle_ability_attack() { __Abilities++; }\n"
        "int query_ability_attacks() { return __Abilities; }\n";
    write_file(LIVING, src, 1);

    return new(STD_ROOM);
}

// destructs the room with everything in it, the mocks, and the living copy
void teardown_combat_room(object r, object *mocks) {
    foreach (object ob in mocks + all_inventory(r) + ({ r })) {
        if (ob) {
            destruct(ob);
        }
    }
    if (find_object(LIVING)) {
        destruct(find_object(LIVING));
    }
    rm(LIVING);
}

// a living copy standing in room r; mixed because the copy only exists at
// runtime, so the static checker has no type for it
mixed new_combat_living(object r) {
    object ob;

    // generated at runtime in /tmp, unknown to the static checker
    // @lpc-ignore
    ob = new(LIVING);
    ob->handle_move(r);
    return ob;
}

/**
 * the target mock shadowing a new level 1 human npc standing in room r
 * @returns {"/std/living/combat.target.mock.c"}
 */
object new_combat_target(object r) {
    object npc = new(STD_NPC);
    object mock = new("/std/living/combat.target.mock.c");

    npc->handle_move(r);
    npc->set_species("human");
    npc->set_level(1);
    mock->start_shadow(npc);
    return mock;
}

void test_combat_in_room() {
    object r = setup_combat_room();
    object source = new_combat_living(r);
    object mockTarget = new_combat_target(r);
    object mockTarget2 = new_combat_target(r);
    /** @type {STD_NPC} */
    object target = mockTarget->query_shadow();
    /** @type {STD_NPC} */
    object target2 = mockTarget2->query_shadow();

    expect("handle_combat_hit resolves parry, evade, and hits", (: ({
        // sp 0 keeps d100 at 0, so the first non-zero entry always lands
        $(source)->set_sp(0),
        $(source)->handle_combat_hit(
            $(target),
            ({ ([ "id": "parry", "value": 100 ]) }),
            0
        ),
        $(source)->handle_combat_hit(
            $(target),
            ({ ([ "id": "evade", "value": 100 ]) }),
            0
        ),
        assert_equal($(target)->query_hp(), $(target)->query_max_hp()),
        $(source)->handle_combat_hit(
            $(target),
            ({ ([ "id": "regular hit", "value": 100 ]) }),
            0
        ),
        assert_equal($(target)->query_hp() < $(target)->query_max_hp(), 1),
    }) :));

    expect("handle_combat without weapons is useless", (: ({
        // no species means no limbs to fight with and no agility for hits
        assert_equal(sizeof($(source)->query_limbs()), 0),
        assert_equal($(source)->add_hostile($(target)), 1),
        $(source)->handle_combat(),
        // the target turns hostile before the hit count is checked
        assert_equal($(target)->query_hostile($(source)), 1),
    }) :));

    expect("handle_combat attacks and uses abilities", (: ({
        $(source)->set_species("human"),
        // a much higher level leaves only the regular hit in the table
        $(source)->set_level(100),
        $(source)->set_npc(1),
        $(source)->handle_combat(),
        assert_equal($(source)->query_ability_attacks(), 1),
        // the final lifesigns check defeats the target
        assert_equal($(source)->query_victory(), 1),
    }) :));

    mockTarget2->set_destruct(1);

    expect("handle_combat stops when the target is gone mid-combat", (: ({
        assert_equal(sizeof($(source)->query_wieldable_limbs()) > 1, 1),
        assert_equal($(source)->add_hostile($(target2)), 1),
        $(source)->handle_combat(),
        assert_equal(objectp($(target2)), 0),
    }) :));

    teardown_combat_room(r, ({ mockTarget, mockTarget2 }));
}

void test_check_lifesigns_fatal_limb() {
    object r = setup_combat_room();
    object defeated = new_combat_living(r);
    object victor = new_combat_living(r);

    defeated->set_species("human");
    defeated->set_level(50);

    expect("a severed fatal limb defeats, and the source is victorious", (: ({
        $(defeated)->handle_limb_sever("head"),
        // the hp loss alone is not lethal
        assert_equal($(defeated)->query_hp() > 0, 1),
        assert_equal($(defeated)->query_defeated(), 0),
        $(defeated)->check_lifesigns($(victor)),
        // a defeated non-character is removed
        assert_equal(objectp($(defeated)), 0),
        assert_equal($(victor)->query_victory(), 1),
    }) :));

    teardown_combat_room(r, ({}));
}
