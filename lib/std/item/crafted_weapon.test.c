inherit M_TEST;

/**
 * @var {"/std/item/crafted_weapon"} testOb
 */

void test_set_crafted() {
    expect("crafted weapons derive from pattern and tier", (: ({
        assert_equal(testOb->is_weapon(), 1),
        assert_equal(testOb->is_crafted(), 1),
        assert_equal(testOb->set_crafted("sword", 3), 1),
        assert_equal(testOb->query_short(), "a copper sword"),
        assert_equal(testOb->query_name(), "copper sword"),
        assert_equal(testOb->query_type(), "blade"),
        assert_equal(testOb->query_hands(), 1),
        assert_equal(testOb->query_wc(), 3),
        assert_equal(testOb->query_value(), 60),
        assert_equal(testOb->query_crafted_pattern(), "sword"),
        assert_equal(testOb->query_crafted_tier(), 3),
        assert_equal(testOb->id("sword"), 1),
        assert_equal(testOb->id("copper"), 1),
        assert_equal(testOb->id("copper sword"), 1),
        assert_equal(testOb->query_autoload_data(), ({ "sword", 3 })),
        assert_equal(testOb->set_crafted("club", 9), 1),
        assert_equal(testOb->query_short(), "an ash club"),
        assert_equal(testOb->query_type(), "blunt"),
    }) :));
}

void test_set_crafted_invalid() {
    expect("set_crafted rejects bad input and leaves the object alone", (: ({
        assert_equal(testOb->set_crafted("sword", 3), 1),
        assert_equal(testOb->set_crafted("boots", 3), 0),
        assert_equal(testOb->set_crafted("nothing", 3), 0),
        assert_equal(testOb->set_crafted("sword", 0), 0),
        assert_equal(testOb->set_crafted("sword", 11), 0),
        assert_equal(testOb->set_crafted(UNDEFINED, 3), 0),
        assert_equal(testOb->query_short(), "a copper sword"),
        assert_equal(testOb->query_crafted_tier(), 3),
    }) :));
}

void test_two_handed() {
    expect("two handed patterns set hands", (: ({
        assert_equal(testOb->set_crafted("greatsword", 10), 1),
        assert_equal(testOb->query_hands(), 2),
        assert_equal(testOb->query_wc(), 22),
    }) :));
}

void test_autoload() {
    object ob = new(STD_CRAFTED_WEAPON);

    expect("crafted weapons round trip through autoload", (: ({
        $(ob)->restore_autoload(({ "sword", 3 })),
        assert_equal($(ob)->query_short(), "a copper sword"),
        assert_equal($(ob)->query_wc(), 3),
    }) :));
    destruct(ob);
}

void test_restore_autoload_unknown() {
    object ob = testOb;

    testOb->restore_autoload(({ "nothing", 3 }));

    expect("bad autoload data removes the object without error", (: ({
        assert_equal(objectp($(ob)), 0),
    }) :));
}

void test_restore_autoload_short() {
    object ob = testOb;

    testOb->restore_autoload(({ "sword" }));

    expect("bad autoload data removes the object without error", (: ({
        assert_equal(objectp($(ob)), 0),
    }) :));
}

void test_restore_autoload_undefined() {
    object ob = testOb;

    testOb->restore_autoload(UNDEFINED);

    expect("bad autoload data removes the object without error", (: ({
        assert_equal(objectp($(ob)), 0),
    }) :));
}

void test_restore_autoload_badtypes() {
    object ob = testOb;

    testOb->restore_autoload(({ 1, "x" }));

    expect("bad autoload data removes the object without error", (: ({
        assert_equal(objectp($(ob)), 0),
    }) :));
}
