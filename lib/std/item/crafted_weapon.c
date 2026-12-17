inherit STD_WEAPON;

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
    if (!p || p["kind"] != "weapon" || tier < 1 || tier > 10) {
        return 0;
    }
    material = STD_RESOURCE->query_material(p["primary"], tier * 2);
    article = member_array(material[0], "aeiou") > -1 ? "an " : "a ";

    __Pattern = pattern;
    __Tier = tier;
    set_type(p["type"]);
    set_hands(p["hands"]);
    set_wc(D_CRAFT->query_stat(pattern, tier));
    set_value(D_CRAFT->query_value(pattern, tier));
    set_name(material + " " + pattern);
    set_id(({ pattern, material, material + " " + pattern }));
    set_short(article + material + " " + pattern);
    set_long("A " + pattern + " crafted from " + material + ".");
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
    set_name("crafted weapon");
    set_id(({ "weapon" }));
    set_short("a crafted weapon");
    set_long("A crafted weapon.");
}
