inherit M_TEST;

/**
 * @var {"/std/resource/pickaxe"} testOb
 */

void test_pickaxe() {
    expect("pickaxe should be setup with name and id", (: ({
        assert_equal(testOb->id("pickaxe"), 1),
        assert_equal(testOb->query_value(), 25),
    }) :));
}
