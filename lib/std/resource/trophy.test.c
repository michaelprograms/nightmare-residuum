inherit M_TEST;

/**
 * @var {"/std/resource/trophy"} testOb
 */

void test_trophy() {
    expect("trophy names itself and values by level", (: ({
        assert_equal(testOb->is_trophy(), 1),
        testOb->set_trophy("crow feather", 4),
        assert_equal(testOb->query_name(), "crow feather"),
        assert_equal(testOb->query_short(), "a crow feather"),
        assert_equal(testOb->query_value(), 15),
        assert_equal(testOb->query_autoload_data(), ({ "crow feather", 4 })),
        testOb->set_trophy("rat tail", 0),
        assert_equal(testOb->query_value(), 6),
        assert_catch(
            (: testOb->set_trophy(UNDEFINED, 1) :),
            "*Bad argument 1 to trophy->set_trophy\n"
        ),
    }) :));
}

void test_articles_and_ids() {
    expect("trophy picks an article and ids by name", (: ({
        testOb->set_trophy("ant mandible", 1),
        assert_equal(testOb->query_short(), "an ant mandible"),
        assert_equal(testOb->id("ant mandible"), 1),
        assert_equal(testOb->id("mandible"), 1),
        assert_equal(testOb->query_value(), 6),
        assert_catch(
            (: testOb->set_trophy("", 1) :),
            "*Bad argument 1 to trophy->set_trophy\n"
        ),
    }) :));
}

void test_autoload() {
    object ob = new(STD_TROPHY);

    expect("trophies round trip through autoload data", (: ({
        testOb->set_trophy("dog fang", 3),
        assert_equal(testOb->query_autoload_data(), ({ "dog fang", 3 })),
        $(ob)->restore_autoload(({ "dog fang", 3 })),
        assert_equal($(ob)->query_short(), "a dog fang"),
        assert_equal($(ob)->query_level(), 3),
    }) :));
    destruct(ob);
}

void test_set_level() {
    expect("set_level before a trophy name keeps the default", (: ({
        testOb->set_level(5),
        assert_equal(testOb->query_short(), "a trophy"),
        testOb->set_trophy("cat claw", 1),
        testOb->set_level(5),
        assert_equal(testOb->query_value(), 18),
        assert_equal(testOb->query_short(), "a cat claw"),
    }) :));
}

void test_restore_autoload() {
    expect("restore_autoload applies valid data", (: ({
        testOb->restore_autoload(({ "rat tail", 2 })),
        assert_equal(testOb->query_short(), "a rat tail"),
        assert_equal(testOb->query_level(), 2),
    }) :));
}

void test_restore_autoload_short() {
    object ob = testOb;

    testOb->restore_autoload(({ "rat tail" }));

    expect("short data removes the object without error", (: ({
        assert_equal(objectp($(ob)), 0),
    }) :));
}

void test_restore_autoload_undefined() {
    object ob = testOb;

    testOb->restore_autoload(UNDEFINED);

    expect("undefined data removes the object without error", (: ({
        assert_equal(objectp($(ob)), 0),
    }) :));
}

void test_restore_autoload_empty() {
    object ob = testOb;

    testOb->restore_autoload(({ "", 2 }));

    expect("empty name removes the object without error", (: ({
        assert_equal(objectp($(ob)), 0),
    }) :));
}

void test_long_article() {
    expect("long uses the same article as the short", (: ({
        testOb->set_trophy("ant mandible", 1),
        assert_equal(
            testOb->query_long(),
            "An ant mandible taken from a creature."
        ),
        testOb->set_trophy("rat tail", 1),
        assert_equal(
            testOb->query_long(),
            "A rat tail taken from a creature."
        ),
    }) :));
}
