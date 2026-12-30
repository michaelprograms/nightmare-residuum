inherit M_TEST;

/**
 * @var {"/daemon/craft"} testOb
 */

private object *add_resources(object character, string type, int tier, int n) {
    object *obs = ({});

    for (int i = 0; i < n; i++) {
        object r = new(STD_RESOURCE);

        r->set_type(type);
        r->set_level(tier * 2);
        r->handle_move(character);
        obs += ({ r });
    }
    return obs;
}

private int count_resources(object character) {
    int n = 0;

    foreach (object ob in all_inventory(character)) {
        if (/** @type {STD_RESOURCE} */ (ob)->is_resource()) {
            n++;
        }
    }
    return n;
}

void test_patterns() {
    expect("patterns are queryable", (: ({
        assert_equal(sizeof(testOb->query_patterns()), 13),
        assert_equal(
            testOb->query_pattern("sword")["cost"],
            ([ "ore": 3, "wood": 1 ])
        ),
        assert_equal(testOb->query_pattern("sword")["kind"], "weapon"),
        assert_equal(testOb->query_pattern("boots")["plural"], 1),
        assert_equal(testOb->query_pattern("nothing"), 0),
    }) :));
}

void test_stat_curve() {
    expect("stats follow the tier curve", (: ({
        assert_equal(testOb->query_stat("sword", 1), 1),
        assert_equal(testOb->query_stat("sword", 10), 10),
        assert_equal(testOb->query_stat("knife", 1), 1),
        assert_equal(testOb->query_stat("knife", 10), 7),
        assert_equal(testOb->query_stat("greatsword", 10), 22),
        assert_equal(testOb->query_stat("boots", 1), 1),
        assert_equal(testOb->query_stat("boots", 10), 5),
        assert_equal(testOb->query_stat("coat", 10), 7),
        assert_equal(testOb->query_stat("sword", 0), 0),
        assert_equal(testOb->query_stat("sword", 11), 0),
        assert_equal(testOb->query_stat("nothing", 1), 0),
        assert_equal(testOb->query_value("sword", 1), 20),
        assert_equal(testOb->query_value("sword", 3), 60),
        assert_equal(testOb->query_value("sword", 0), 0),
        assert_equal(testOb->query_value("nothing", 1), 0),
    }) :));
}

void test_material_tier() {
    expect("material words resolve to tiers", (: ({
        assert_equal(testOb->query_material_tier("sword", "copper"), 3),
        assert_equal(testOb->query_material_tier("boots", "supple"), 5),
        assert_equal(testOb->query_material_tier("sword", "cedar"), 0),
        assert_equal(testOb->query_material_tier("nothing", "copper"), 0),
    }) :));
}

void test_query_missing() {
    object character = new(STD_CHARACTER);

    add_resources(character, "ore", 3, 2);
    expect("query_missing reports what is still needed", (: ({
        assert_equal(
            testOb->query_missing($(character), "sword", 3),
            ([ "ore": 1, "wood": 1 ])
        ),
        // wrong tier does not count
        assert_equal(
            testOb->query_missing($(character), "sword", 4),
            ([ "ore": 3, "wood": 1 ])
        ),
        assert_equal(
            testOb->query_missing($(character), "knife", 3),
            ([])
        ),
        assert_equal(testOb->query_missing($(character), "nothing", 3), 0),
        assert_equal(testOb->query_missing($(character), "sword", 0), 0),
        assert_equal(testOb->query_missing($(character), "sword", 11), 0),
    }) :));

    foreach (object ob in all_inventory(character)) {
        /** @type {STD_ITEM} */ (ob)->handle_remove();
    }
    if (character) destruct(character);
}

void test_handle_craft() {
    object character = new(STD_CHARACTER);
    object item;

    add_resources(character, "ore", 3, 3);
    add_resources(character, "wood", 3, 1);
    item = testOb->handle_craft(character, "sword", 3);

    expect("handle_craft makes an item and consumes ingredients", (: ({
        assert_equal(objectp($(item)), 1),
        assert_equal($(item)->is_weapon(), 1),
        assert_equal($(item)->query_short(), "a copper sword"),
        assert_equal(environment($(item)), $(character)),
        assert_equal(count_resources($(character)), 0),
    }) :));

    if (item) item->handle_remove();
    if (character) destruct(character);
}

void test_handle_craft_missing() {
    object character = new(STD_CHARACTER);
    mixed result;

    add_resources(character, "ore", 3, 3);
    add_resources(character, "wood", 1, 1);
    result = testOb->handle_craft(character, "sword", 3);

    expect("handle_craft fails without the materials", (: ({
        assert_equal($(result), "You do not have the materials."),
        assert_equal(
            testOb->query_missing($(character), "sword", 3),
            ([ "wood": 1 ])
        ),
        assert_equal(count_resources($(character)), 4),
    }) :));

    foreach (object ob in all_inventory(character)) {
        /** @type {STD_ITEM} */ (ob)->handle_remove();
    }
    if (character) destruct(character);
}

void test_handle_craft_invalid() {
    object character = new(STD_CHARACTER);

    expect("handle_craft rejects bad patterns and tiers", (: ({
        assert_equal(
            testOb->handle_craft($(character), "nothing", 3),
            "You do not know how to craft that."
        ),
        assert_equal(
            testOb->handle_craft($(character), "sword", 0),
            "That cannot be crafted."
        ),
        assert_equal(
            testOb->handle_craft($(character), "sword", 11),
            "That cannot be crafted."
        ),
    }) :));

    if (character) destruct(character);
}

void test_handle_craft_surplus() {
    object character = new(STD_CHARACTER);
    object item;

    add_resources(character, "ore", 3, 5);
    add_resources(character, "wood", 3, 1);
    item = testOb->handle_craft(character, "sword", 3);

    expect("handle_craft consumes only the cost", (: ({
        assert_equal(objectp($(item)), 1),
        assert_equal(count_resources($(character)), 2),
    }) :));

    if (item) item->handle_remove();
    foreach (object ob in all_inventory(character)) {
        /** @type {STD_ITEM} */ (ob)->handle_remove();
    }
    if (character) destruct(character);
}

void test_handle_craft_armor() {
    object character = new(STD_CHARACTER);
    object item;

    add_resources(character, "hide", 5, 2);
    item = testOb->handle_craft(character, "boots", 5);

    expect("handle_craft makes armor", (: ({
        assert_equal(objectp($(item)), 1),
        assert_equal($(item)->is_armor(), 1),
        assert_equal($(item)->query_short(), "supple boots"),
        assert_equal(count_resources($(character)), 0),
    }) :));

    if (item) item->handle_remove();
    if (character) destruct(character);
}

void test_handle_craft_cannot_carry() {
    object mock = new("/std/npc.mock.c");
    object character = new(STD_CHARACTER);
    object *res;
    mixed result;

    mock->start_shadow(character);
    res = add_resources(character, "hide", 5, 2);
    mock->set_refuse_receive(1);
    result = testOb->handle_craft(character, "boots", 5);

    expect("handle_craft keeps ingredients when the move fails", (: ({
        assert_equal($(result), "You cannot carry that."),
        assert_equal(count_resources($(character)), 2),
    }) :));

    mock->set_refuse_receive(0);
    mock->stop_shadow();
    if (mock) destruct(mock);
    foreach (object ob in res) {
        if (ob) {
            /** @type {STD_RESOURCE} */ (ob)->handle_remove();
        }
    }
    if (character) destruct(character);
}
