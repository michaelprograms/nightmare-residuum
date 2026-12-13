inherit M_TEST;

/**
 * @var {"/std/user/character"} testOb
 */

void test_character_name() {
    expect("character name sets up character", (: ({
        assert_equal(testOb->query_character(), UNDEFINED),

        testOb->set_character_name("test"),
        assert_equal(testOb->query_character()->is_character(), 1),
        assert_equal(testOb->query_character()->query_user(), testOb),

        // clearing the name replaces the character and keeps the user link
        testOb->set_character_name(0),
        assert_equal(testOb->query_character()->is_character(), 1),
        assert_equal(testOb->query_character()->query_key_name(), 0),
        assert_equal(testOb->query_character()->query_user(), testOb),

        testOb->query_character()->handle_remove(),
        assert_equal(testOb->query_character(), UNDEFINED),
    }) :));
}
