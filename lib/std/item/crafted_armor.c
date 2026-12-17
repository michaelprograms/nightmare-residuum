inherit STD_ARMOR;

nosave private string __Pattern;
nosave private int __Tier;

int is_crafted() {
    return 1;
}

string query_crafted_pattern() {
    return __Pattern;
}
int query_crafted_tier() {
    return __Tier;
}

int set_crafted(string pattern, int tier) {
    mapping p;
    string material;
    string article;

    if (!stringp(pattern) || undefinedp(tier) || !intp(tier)) {
        return 0;
    }
    p = D_CRAFT->query_pattern(pattern);
    if (!p || p["kind"] != "armor" || tier < 1 || tier > 10) {
        return 0;
    }
    material = STD_RESOURCE->query_material(p["primary"], tier * 2);
    if (p["plural"]) {
        article = "";
    } else {
        article = member_array(material[0], "aeiou") > -1 ? "an " : "a ";
    }

    __Pattern = pattern;
    __Tier = tier;
    set_type(p["type"]);
    set_limbs(p["limbs"]);
    set_ac(D_CRAFT->query_stat(pattern, tier));
    set_value(D_CRAFT->query_value(pattern, tier));
    set_name(material + " " + pattern);
    set_id(({ pattern, material, material + " " + pattern }));
    set_short(article + material + " " + pattern);
    if (p["plural"]) {
        set_long("A set of " + material + " " + pattern + ".");
    } else {
        set_long(capitalize(article) + material + " " + pattern + ".");
    }
    return 1;
}

mixed *query_autoload_data() {
    return ({ __Pattern, __Tier });
}

void restore_autoload(mixed *data) {
    if (!arrayp(data) || sizeof(data) != 2) {
        handle_remove();
    } else if (!stringp(data[0]) || !intp(data[1])) {
        handle_remove();
    } else if (!set_crafted(data[0], data[1])) {
        handle_remove();
    }
}

void create() {
    ::create();
    set_autoload(1);
    set_name("crafted armor");
    set_id(({ "armor" }));
    set_short("crafted armor");
    set_long("Crafted armor.");
}
