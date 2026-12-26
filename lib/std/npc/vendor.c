inherit STD_NPC;

/** @type {"/std/vendor_inventory"} */
nosave private object __VendorInventory;
nosave private string __VendorCurrency = "copper";
nosave private string *__VendorTypes;
nosave private int __VendorMaxItems = 0;
nosave private string *__VendorBulkTypes = ({});
nosave private int __VendorBulkMax = 0;

int is_vendor() {
    return 1;
}

/**
 * Returns the storage object this vendor uses for its items.
 *
 * @returns {"/std/vendor_inventory.c"}
 */
object query_vendor_inventory() {
    return __VendorInventory;
}

void set_vendor_max_items(int n) {
    __VendorMaxItems = n;
}
int query_vendor_max_items() {
    return __VendorMaxItems;
}

string query_vendor_currency() {
    return __VendorCurrency;
}
void set_vendor_currency(string c) {
    if (!stringp(c)) {
        error("Bad argument 1 to vendor->set_vendor_currency");
    }
    __VendorCurrency = c;
}

string *query_vendor_types() {
    return __VendorTypes;
}
void set_vendor_types(string *types) {
    if (!arrayp(types) || !sizeof(types)) {
        error("Bad argument 1 to vendor->set_vendor_types");
    }
    __VendorTypes = types;
}

string *query_vendor_bulk_types() {
    return __VendorBulkTypes;
}
void set_vendor_bulk_types(string *types) {
    if (!arrayp(types) || !sizeof(types)) {
        error("Bad argument 1 to vendor->set_vendor_bulk_types");
    }
    __VendorBulkTypes = types;
}

int query_vendor_bulk_max() {
    return __VendorBulkMax;
}
void set_vendor_bulk_max(int n) {
    if (undefinedp(n) || !intp(n) || n < 0) {
        error("Bad argument 1 to vendor->set_vendor_bulk_max");
    }
    __VendorBulkMax = n;
}

/**
 * Whether the item belongs to one of the vendor's bulk types.
 *
 * @param {STD_ITEM} item the item to check
 */
private int is_bulk(object item) {
    return sizeof((({ base_name(item) + ".c" }) + deep_inherit_list(item)) & __VendorBulkTypes) > 0;
}

int handle_remove() {
    if (__VendorInventory) {
        __VendorInventory->clear_inventory();
        __VendorInventory->handle_remove();
    }
    return ::handle_remove();
}

/* ----- list ----- */

/**
 * Lists out the vendor inventory's items.
 *
 * @param str the text to filter inventory items by
 * @param {STD_LIVING} po the previous object requesting the list
 */
void handle_list(string str, object po) {
    /** @type {STD_ITEM*} items */
    object *items = ({});

    if (str) {
        items = filter(
            __VendorInventory->query_item_contents(),
            (: $1 && (strsrch(
                $1->query_name(),
                $(str)
            ) > -1 || $1->query_type() == $(str)) :)
        );
    } else {
        items = __VendorInventory->query_item_contents();
    }

    if (!sizeof(items)) {
        if (str) {
            handle_command("say I don't have any '" + str + "' for sale.");
        } else {
            handle_command("say I don't have any items for sale right now, " + po->query_cap_name() + ".");
        }
        return;
    }

    if (str) {
        handle_command("say I have the following '" + str + "' items, " + po->query_cap_name() + ".");
    } else {
        handle_command("say I have the following items, " + po->query_cap_name() + ".");
    }
    foreach (object ob in items) {
        message(
            "action",
            sprintf(
                "  %-30s%s %s",
                ob->query_short(),
                format_integer(ob->query_value()),
                query_vendor_currency()
            ),
            po
        );
    }
}

/* ----- buy ----- */

/**
 * Buy an item from the vendor inventory.
 *
 * @param str the text to filter inventory items by
 * @param {STD_LIVING} po the previous object requesting the list
 */
void handle_buy(string str, object po) {
    /** @type {STD_ITEM} */
    object item;
    int value;

    if (!str || !(item = present(str, __VendorInventory))) {
        handle_command("say I don't have any '" + str + "' for sale.");
        return;
    }

    value = item->query_value();
    if (value > po->query_currency(__VendorCurrency)) {
        handle_command("say You can't afford " + item->query_short() + ".");
        return;
    }

    handle_command("say Here's your " + item->query_short() + ", " + po->query_cap_name() + "!");
    message(
        "action",
        "You buy " + item->query_short() + " for " + value + " " + __VendorCurrency + ".",
        po
    );
    message(
        "action",
        po->query_cap_name() + " buys " + item->query_short() + ".",
        environment(po),
        po
    );

    po->add_currency(__VendorCurrency, -value);
    if (!item->handle_move(po)) {
        message(
            "action",
            "You cannot hold " + item->query_short() + " and it falls from your grasp.",
            po
        );
        message(
            "action",
            po->query_cap_name() + " cannot hold " + item->query_short() + " and it falls from " + possessive(po) + " grasp.",
            environment(po),
            po
        );
        item->handle_move(environment(po));
    }
}

/* ----- sell ----- */

/**
 * Sell an item to the vendor.
 *
 * @param {STD_ITEM} item the object being sold to the vendor
 * @param {STD_LIVING} po the previous object selling the item
 */
void handle_sell(object item, object po) {
    int value;
    int bulk;
    int shelved;

    if (!item) {
        handle_command("say You don't have an item to sell.");
        return;
    }
    bulk = sizeof(__VendorBulkTypes) && is_bulk(item);
    if (!bulk && (!sizeof(__VendorTypes) || sizeof((({ base_name(item) + ".c" }) + deep_inherit_list(item)) & __VendorTypes) == 0)) {
        handle_command("say I don't buy " + item->query_type() + " items.");
        return;
    }
    if (bulk) {
        shelved = sizeof(filter(
            __VendorInventory->query_item_contents(),
            (: $1 && $1 != $(item) && $1->query_name() == $(item)->query_name() :)
        )) < __VendorBulkMax;
    } else if (sizeof(filter(
        __VendorInventory->query_item_contents(),
        (: $1 && !is_bulk($1) :)
    )) >= __VendorMaxItems) {
        handle_command("say My shop is full, I can't buy any more items.");
        return;
    }
    if (!bulk || shelved) {
        if (!item->handle_move(__VendorInventory)) {
            handle_command("say I can't take " + item->query_short() + ".");
            return;
        }
    } else if (environment(item) == __VendorInventory) {
        handle_command("say I can't take " + item->query_short() + ".");
        return;
    }
    value = item->query_value() * 50 / 100;
    po->add_currency(__VendorCurrency, value);
    message(
        "action",
        "You sell " + item->query_short() + " for " + value + " " + __VendorCurrency + ".",
        po
    );
    message(
        "action",
        po->query_cap_name() + " sells " + item->query_short() + ".",
        environment(po),
        po
    );
    if (bulk && !shelved) {
        item->handle_remove();
    }
}

/* ----- object applies ----- */

void create() {
    ::create();
    if (clonep()) {
        __VendorInventory = new("/std/vendor_inventory.c");
        __VendorInventory->handle_move(this_object());
    }
}

/* ----- parser applies ----- */

mixed direct_list_from_obj(mixed args...) {
    object po = previous_object();
    object ob;
    if (sizeof(args)) {
        ob = args[0];
        return environment(ob) == environment(po);
    } else {
        return 0;
    }
}
mixed direct_list_str_from_obj(mixed args...) {
    object po = previous_object();
    object ob;
    if (sizeof(args) > 1) {
        ob = args[1];
        return environment(ob) == environment(po);
    } else {
        return 0;
    }
}
mixed direct_buy_str_from_obj(mixed args...) {
    object po = previous_object();
    object ob;
    if (sizeof(args) > 1) {
        ob = args[1];
        return environment(ob) == environment(po);
    } else {
        return 0;
    }
}
