nosave private mapping __Patterns = ([
    "knife": ([
        "kind": "weapon", "type": "blade", "hands": 1, "primary": "ore",
        "cost": ([ "ore": 2 ]), "power": 75,
    ]),
    "sword": ([
        "kind": "weapon", "type": "blade", "hands": 1, "primary": "ore",
        "cost": ([ "ore": 3, "wood": 1 ]), "power": 100,
    ]),
    "greatsword": ([
        "kind": "weapon", "type": "blade", "hands": 2, "primary": "ore",
        "cost": ([ "ore": 5, "wood": 1, "salvage": 1 ]), "power": 220,
    ]),
    "club": ([
        "kind": "weapon", "type": "blunt", "hands": 1, "primary": "wood",
        "cost": ([ "wood": 3 ]), "power": 75,
    ]),
    "mace": ([
        "kind": "weapon", "type": "blunt", "hands": 1, "primary": "ore",
        "cost": ([ "ore": 3, "wood": 1 ]), "power": 100,
    ]),
    "maul": ([
        "kind": "weapon", "type": "blunt", "hands": 2, "primary": "ore",
        "cost": ([ "ore": 4, "wood": 2, "salvage": 1 ]), "power": 220,
    ]),
    "cap": ([
        "kind": "armor", "type": "hat", "limbs": ({ "head" }), "plural": 0,
        "primary": "hide", "cost": ([ "hide": 2 ]), "power": 100,
    ]),
    "vest": ([
        "kind": "armor", "type": "shirt",
        "limbs": ({ "torso", "left arm", "right arm" }), "plural": 0,
        "primary": "hide", "cost": ([ "hide": 4 ]), "power": 100,
    ]),
    "leggings": ([
        "kind": "armor", "type": "pants",
        "limbs": ({ "left leg", "right leg" }), "plural": 1,
        "primary": "hide", "cost": ([ "hide": 3 ]), "power": 100,
    ]),
    "gloves": ([
        "kind": "armor", "type": "gloves",
        "limbs": ({ "left hand", "right hand" }), "plural": 1,
        "primary": "hide", "cost": ([ "hide": 2 ]), "power": 100,
    ]),
    "boots": ([
        "kind": "armor", "type": "boots",
        "limbs": ({ "left foot", "right foot" }), "plural": 1,
        "primary": "hide", "cost": ([ "hide": 2 ]), "power": 100,
    ]),
    "coat": ([
        "kind": "armor", "type": "coat",
        "limbs": ({ "torso", "left arm", "right arm" }), "plural": 0,
        "primary": "hide", "cost": ([ "hide": 3, "salvage": 2 ]),
        "power": 150,
    ]),
    "shield": ([
        "kind": "armor", "type": "shield",
        "limbs": ({ "left arm", "left hand" }), "plural": 0,
        "primary": "wood", "cost": ([ "wood": 3, "salvage": 2 ]),
        "power": 150,
    ]),
]);

string *query_patterns() {
    return sort_array(keys(__Patterns), 1);
}

mapping query_pattern(string name) {
    if (!stringp(name) || !mapp(__Patterns[name])) {
        return 0;
    }
    return copy(__Patterns[name]);
}

int query_stat(string name, int tier) {
    mapping p;
    int stat;

    if (!stringp(name) || !mapp(__Patterns[name]) || tier < 1 || tier > 10) {
        return 0;
    }
    p = __Patterns[name];
    if (p["kind"] == "weapon") {
        stat = tier * p["power"] / 100;
    } else {
        stat = ((tier + 1) / 2) * p["power"] / 100;
    }
    return stat < 1 ? 1 : stat;
}

int query_value(string name, int tier) {
    int total = 0;

    if (!stringp(name) || !mapp(__Patterns[name]) || tier < 1 || tier > 10) {
        return 0;
    }
    foreach (string type, int n in __Patterns[name]["cost"]) {
        total += n;
    }
    return tier * 5 * total;
}

int query_material_tier(string name, string material) {
    string primary;

    if (!stringp(name) || !stringp(material) || !mapp(__Patterns[name])) {
        return 0;
    }
    primary = __Patterns[name]["primary"];
    for (int tier = 1; tier <= 10; tier++) {
        if (STD_RESOURCE->query_material(primary, tier * 2) == material) {
            return tier;
        }
    }
    return 0;
}

/**
 * Collect the character's top-level resources of a type and tier.
 *
 * @param {STD_CHARACTER} character the character to search
 * @param type the resource type
 * @param tier the resource tier
 */
private object *find_resources(object character, string type, int tier) {
    object *found = ({});

    foreach (object ob in all_inventory(character)) {
        /** @type {STD_RESOURCE} */
        object resource = ob;

        if (resource->is_resource() && resource->query_type() == type &&
            resource->query_tier() == tier) {
            found += ({ ob });
        }
    }
    return found;
}

/**
 * Work out which ingredients a character still needs for a pattern.
 *
 * @param {STD_CHARACTER} character the character crafting
 * @param name the pattern name
 * @param tier the tier to craft
 */
mapping query_missing(object character, string name, int tier) {
    mapping missing = ([]);
    int have;

    if (!objectp(character) || !stringp(name) || !mapp(__Patterns[name]) ||
        tier < 1 || tier > 10) {
        return 0;
    }
    foreach (string type, int n in __Patterns[name]["cost"]) {
        have = sizeof(find_resources(character, type, tier));
        if (have < n) {
            missing[type] = n - have;
        }
    }
    return missing;
}

/**
 * Craft an item of a pattern and tier for a character.
 *
 * @param {STD_CHARACTER} character the character crafting
 * @param name the pattern name
 * @param tier the tier to craft
 */
mixed handle_craft(object character, string name, int tier) {
    mapping p;
    mapping missing;
    object item;
    object *consume = ({});
    object *found;

    if (!objectp(character) || !stringp(name) || !mapp(__Patterns[name])) {
        return "You do not know how to craft that.";
    }
    if (tier < 1 || tier > 10) {
        return "That cannot be crafted.";
    }
    missing = query_missing(character, name, tier);
    if (sizeof(missing)) {
        return "You do not have the materials.";
    }
    p = __Patterns[name];
    if (p["kind"] == "weapon") {
        item = new(STD_CRAFTED_WEAPON);
    } else {
        item = new(STD_CRAFTED_ARMOR);
    }
    item->set_crafted(name, tier);
    if (!item->handle_move(character)) {
        item->handle_remove();
        return "You cannot carry that.";
    }
    foreach (string type, int count in p["cost"]) {
        found = find_resources(character, type, tier);
        consume += found[0..count - 1];
    }
    foreach (object ob in consume) {
        /** @type {STD_RESOURCE} */ (ob)->handle_remove();
    }
    return item;
}
