inherit M_TEST;
inherit STD_OBJECT;

/**
 * @var {"/std/resource/harvestable"} testOb
 */

nosave private int __Refuse = 0;

// this test object doubles as a character that can refuse resources
int can_receive(object ob) {
    return !(__Refuse && /** @type {STD_RESOURCE} */ (ob)->is_resource());
}

void test_direct_harvest_obj() {
    object r = new(STD_ROOM);

    expect("direct_harvest_obj returns true", (: ({
        // check initial lack of environments
        assert_equal(environment(testOb), 0),
        assert_equal(environment(), 0),
        assert_equal(testOb->direct_harvest_obj(), 0),  // failure

        // check mismatch environments
        assert_equal(handle_move("/domain/Nowhere/room/void.c"), 1),
        assert_equal(testOb->handle_move($(r)), 1),
        assert_equal(testOb->direct_harvest_obj(), 0),  // failure

        // check matching environments
        assert_equal(handle_move($(r)), 1),
        assert_equal(testOb->direct_harvest_obj(), 1),  // success

        // cleanup
        assert_equal(testOb->handle_move("/domain/Nowhere/room/void.c"), 1),
        assert_equal(
            this_object()->handle_move("/domain/Nowhere/room/void.c"),
            1
        ),
    }) :));

    if (r) destruct(r);
}

void test_set_type_error() {
    expect("set_type rejects unknown types", (: ({
        assert_catch(
            (: testOb->set_type("nothing") :),
            "*Bad argument 1 to harvestable->set_type\n"
        ),
    }) :));
}

void test_type() {
    expect("type is queryable and settable", (: ({
        assert_equal(testOb->query_type(), ""),

        // invalid types
        assert_catch(
            (: testOb->set_type("hide") :),  // hide never a node
            "*Bad argument 1 to harvestable->set_type\n"
        ),
        assert_equal(testOb->query_type(), ""),

        // valid types
        testOb->set_type("ore"),
        assert_equal(testOb->query_type(), "ore"),
        testOb->set_type("salvage"),
        assert_equal(testOb->query_type(), "salvage"),
    }) :));
}

void test_harvest_no_type() {
    object npc = new(STD_NPC);

    expect("harvest with no node type does nothing", (: ({
        // the switch default branch returns early
        testOb->handle_harvest($(npc)),
        assert_equal(objectp(testOb), 1),
    }) :));

    if (npc) destruct(npc);
}

void test_harvest_without_tool() {
    object npc = new(STD_NPC);

    expect("harvest without the right tool warns and stops", (: ({
        // each node type routes to its own tool, all missing here, so the
        // node is never consumed
        testOb->set_type("ore"),
        testOb->handle_harvest($(npc)),
        testOb->set_type("wood"),
        testOb->handle_harvest($(npc)),
        testOb->set_type("salvage"),
        testOb->handle_harvest($(npc)),
        assert_equal(objectp(testOb), 1),
    }) :));

    if (npc) destruct(npc);
}

void test_harvest_success() {
    object r = new(STD_ROOM);
    object npc = new(STD_NPC);
    object pickaxe = new("/std/resource/pickaxe.c");

    npc->handle_move(r);
    pickaxe->handle_move(npc);
    testOb->set_type("ore");
    testOb->set_level(1);

    expect("harvest with the right tool yields a resource", (: ({
        assert_equal(present("pickaxe", $(npc)) != 0, 1),
        testOb->handle_harvest($(npc)),
        // node consumed and an ore resource created in the character
        assert_equal(objectp(testOb), 0),
        assert_equal(present("aluminum", $(npc)) != 0, 1),
    }) :));

    if (pickaxe) destruct(pickaxe);
    if (npc) destruct(npc);
    if (r) destruct(r);
}

void test_harvest_failed_move() {
    object pickaxe = new("/std/resource/pickaxe.c");
    object *before;

    pickaxe->handle_move(this_object());
    __Refuse = 1;
    testOb->set_type("ore");
    testOb->set_level(1);
    before = objects((: clonep($1) && base_name($1) == STD_RESOURCE :));

    expect("a refused harvest keeps the node and leaks no clone", (: ({
        testOb->handle_harvest(this_object()),
        assert_equal(objectp(testOb), 1),
        assert_equal(
            sizeof(objects(
                (: clonep($1) && base_name($1) == STD_RESOURCE :)
            )),
            sizeof($(before))
        ),
    }) :));

    __Refuse = 0;
    if (pickaxe) destruct(pickaxe);
}

void test_level() {
    expect("set_level adjusts descriptions", (: ({
        // no type set
        assert_equal(testOb->query_short(), "a resource node"),
        assert_equal(testOb->query_long(), "A resource node."),

        // still no type set
        testOb->set_level(1),
        assert_equal(testOb->query_short(), "a resource node"),
        assert_equal(testOb->query_long(), "A resource node."),

        // ore type: level 1 is tier 1
        testOb->set_type("ore"),
        testOb->set_level(1),
        assert_equal(testOb->query_short(), "a rock containing aluminum ore"),
        assert_equal(
            testOb->query_long(),
            "A rock containing a strip of aluminum ore."
        ),

        // tier mapping: level 3 is tier 2, level 20 is tier 10
        testOb->set_level(3),
        assert_equal(testOb->query_short(), "a rock containing tin ore"),
        testOb->set_level(20),
        assert_equal(testOb->query_short(), "a rock containing titanium ore"),

        // wood type
        testOb->set_type("wood"),
        testOb->set_level(1),
        assert_equal(testOb->query_short(), "a log containing balsa wood"),
        assert_equal(
            testOb->query_long(),
            "A fallen log of balsa wood."
        ),

        // salvage type
        testOb->set_type("salvage"),
        testOb->set_level(1),
        assert_equal(
            testOb->query_short(),
            "a pile of debris containing salvaged wiring"
        ),
        assert_equal(
            testOb->query_long(),
            "A pile of debris containing salvageable wiring."
        ),
        assert_equal(testOb->id("salvage"), 1),
    }) :));
}
