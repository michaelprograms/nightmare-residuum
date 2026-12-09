inherit M_TEST;

/**
 * @var {"/std/living/protection"} testOb
 */

void test_query_and_set_protection() {
    expect("protection is queryable", (: ({
        // initial values
        assert_equal(testOb->query_protection(), 0),

        assert_equal(testOb->set_protection(10), 10),
        assert_equal(testOb->query_protection(), 10),

        assert_equal(testOb->set_protection(123), 123),
        assert_equal(testOb->query_protection(), 123),
    }) :));
}
void test_add_protection() {
    expect("protection is addable", (: ({
        // initial value
        assert_equal(testOb->query_protection(), 0),
        // add
        assert_equal(testOb->add_protection(4, 0), 4),
        assert_equal(testOb->query_protection(), 4),
        // add
        assert_equal(testOb->add_protection(6, 0), 10),
        assert_equal(testOb->query_protection(), 10),
    }) :));
}

void test_remove_protection() {
    expect("protection is removable", (: ({
        // initial value
        assert_equal(testOb->add_protection(10, 0), 10),
        assert_equal(testOb->query_protection(), 10),
        // remove
        assert_equal(testOb->remove_protection(3), 7),
        assert_equal(testOb->query_protection(), 7),
        // remove
        assert_equal(testOb->remove_protection(6), 1),
        assert_equal(testOb->query_protection(), 1),
    }) :));
}

void test_clear_protection() {
    expect("protection is clearable", (: ({
        assert_equal(testOb->add_protection(10, 1), 10),
        assert_equal(testOb->query_protection(), 10),
        assert_equal(testOb->clear_protection(), 0),
        assert_equal(testOb->query_protection(), 0),

        assert_equal(testOb->add_protection(10, 1), 10),
        assert_equal(testOb->add_protection(10, 1), 20),
        assert_equal(testOb->add_protection(10, 1), 30),

        assert_equal(testOb->query_protection(), 30),
        assert_equal(testOb->clear_protection(), 0),
        assert_equal(testOb->query_protection(), 0),
    }) :));
}

private mixed *calloutInfo;
void test_timed_protection() {
    expect("timed protection schedules its own removal", (: ({
        assert_equal(testOb->add_protection(10, 30), 10),
        calloutInfo = filter(call_out_info(), (: $1 && $1[0] == testOb :)),
        assert_equal(sizeof(calloutInfo), 1),
        assert_equal(calloutInfo[0][1], "remove_protection"),
        assert_equal(!!function_exists("remove_protection", testOb), 1),

        // clearing protection cancels the pending removal
        assert_equal(testOb->clear_protection(), 0),
        calloutInfo = filter(call_out_info(), (: $1 && $1[0] == testOb :)),
        assert_equal(sizeof(calloutInfo), 0),
    }) :));
}
