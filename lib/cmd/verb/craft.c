#include <verb.h>

inherit STD_VERB;

void create() {
    verb::create();
    add_rules(({ "", "STR" }));
    set_requirements(REQUIREMENT_BUSY | REQUIREMENT_DISABLE);
    set_syntax("craft [material] [pattern]");
    set_help_text("Your character will attempt to craft an item of the given pattern from the given material, using resources in your inventory. Use craft with no arguments to list the patterns you know.");
}

/**
 * Format a resource type and material into its display name.
 *
 * @param type the resource type
 * @param material the material name
 * @returns {string} ex: "cedar wood" or "salvaged iron"
 */
private string resource_name(string type, string material) {
    if (type == "salvage") {
        return "salvaged " + material;
    }
    return material + " " + type;
}

/**
 * Format a pattern's cost in a stable order.
 *
 * @param cost mapping of resource type to count
 * @returns {string} ex: "3 ore, 1 wood"
 */
private string format_cost(mapping cost) {
    string *parts = ({});

    foreach (string type in sort_array(keys(cost), 1)) {
        parts += ({ cost[type] + " " + type });
    }
    return implode(parts, ", ");
}

/* ----- rule: "" ----- */

int can_craft() {
    return 1;
}
void do_craft() {
    object po = previous_object();
    string *lines = ({});
    mapping pattern;

    foreach (string name in D_CRAFT->query_patterns()) {
        pattern = D_CRAFT->query_pattern(name);
        lines += ({ name + ": " + format_cost(pattern["cost"]) });
    }
    message("action", implode(lines, "\n"), po);
}

/* ----- rule: "STR" ----- */

int can_craft_str(mixed _args...) {
    return 1;
}
/**
 * Craft an item: the last word is the pattern, the rest is the material.
 *
 * @param args the input text
 */
void do_craft_str(mixed args...) {
    object po = previous_object();
    string *words;
    string name, material, text;
    string *lines;
    mapping missing;
    int tier;
    mixed result;

    if (!sizeof(args) || !stringp(args[0])) {
        message("action", "Syntax: craft [material] [pattern]", po);
        return;
    }
    words = explode(lower_case(args[0]), " ") - ({ "" });
    if (sizeof(words) < 2) {
        message("action", "Syntax: craft [material] [pattern]", po);
        return;
    }
    name = words[<1];
    material = implode(words[0..<2], " ");

    if (!mapp(D_CRAFT->query_pattern(name))) {
        message("action", "You do not know how to craft " + name + ".", po);
        return;
    }
    tier = D_CRAFT->query_material_tier(name, material);
    if (tier < 1) {
        message(
            "action",
            "A " + name + " cannot be made from " + material + ".",
            po
        );
        return;
    }
    missing = D_CRAFT->query_missing(po, name, tier);
    if (mapp(missing) && sizeof(missing)) {
        lines = ({});
        foreach (string type in sort_array(keys(missing), 1)) {
            text = STD_RESOURCE->query_material(type, tier * 2);
            lines += ({
                "You need " + missing[type] + " more " +
                resource_name(type, text) + "."
            });
        }
        message("action", implode(lines, "\n"), po);
        return;
    }
    result = D_CRAFT->handle_craft(po, name, tier);
    if (stringp(result)) {
        message("action", result, po);
        return;
    }
    message("action", "You craft " + result->query_short() + ".", po);
    message(
        "action",
        po->query_cap_name() + " crafts " + result->query_short() + ".",
        environment(po),
        po
    );
}
