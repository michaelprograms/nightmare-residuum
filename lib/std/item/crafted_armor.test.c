inherit M_TEST;

/**
 * @var {"/std/item/crafted_armor"} testOb
 */

void test_set_crafted() {
    expect("crafted armor derives from pattern and tier", (: ({
        assert_equal(testOb->is_armor(), 1),
        assert_equal(testOb->is_crafted(), 1),
        assert_equal(testOb->set_crafted("boots", 5), 1),
        assert_equal(testOb->query_short(), "supple boots"),
        assert_equal(testOb->query_name(), "supple boots"),
        assert_equal(testOb->query_type(), "boots"),
        assert_equal(
            testOb->query_limbs(),
            ({ "left foot", "right foot" })
        ),
        assert_equal(testOb->query_ac(), 3),
        assert_equal(testOb->query_value(), 50),
        assert_equal(testOb->query_crafted_pattern(), "boots"),
        assert_equal(testOb->query_crafted_tier(), 5),
        assert_equal(testOb->id("boots"), 1),
        assert_equal(testOb->id("supple"), 1),
        assert_equal(testOb->id("supple boots"), 1),
        assert_equal(testOb->query_autoload_data(), ({ "boots", 5 })),
        assert_equal(testOb->set_crafted("coat", 10), 1),
        assert_equal(testOb->query_short(), "a primal coat"),
        assert_equal(testOb->query_ac(), 7),
        assert_equal(testOb->set_crafted("cap", 8), 1),
        assert_equal(testOb->query_short(), "a hardened cap"),
    }) :));
}

void test_long_wording() {
    expect("long matches plural or singular armor", (: ({
        assert_equal(testOb->set_crafted("boots", 5), 1),
        assert_equal(
            testOb->query_long(),
            "A set of supple boots."
        ),
        assert_equal(testOb->set_crafted("coat", 10), 1),
        assert_equal(
            testOb->query_long(),
            "A primal coat."
        ),
        assert_equal(testOb->set_crafted("cap", 8), 1),
        assert_equal(
            testOb->query_long(),
            "A hardened cap."
        ),
    }) :));
}

void test_set_crafted_invalid() {
    expect("set_crafted rejects bad input and leaves the object alone", (: ({
        assert_equal(testOb->set_crafted("boots", 5), 1),
        assert_equal(testOb->set_crafted("sword", 1), 0),
        assert_equal(testOb->set_crafted("nothing", 1), 0),
        assert_equal(testOb->set_crafted("boots", 0), 0),
        assert_equal(testOb->set_crafted("boots", 11), 0),
        assert_equal(testOb->set_crafted(UNDEFINED, 3), 0),
        assert_equal(testOb->query_short(), "supple boots"),
        assert_equal(testOb->query_crafted_tier(), 5),
    }) :));
}

void test_autoload() {
    object ob = new(STD_CRAFTED_ARMOR);

    expect("crafted armor round trips through autoload", (: ({
        $(ob)->restore_autoload(({ "boots", 5 })),
        assert_equal($(ob)->query_short(), "supple boots"),
        assert_equal($(ob)->query_ac(), 3),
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

    testOb->restore_autoload(({ "boots" }));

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
