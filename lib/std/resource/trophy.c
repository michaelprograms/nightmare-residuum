inherit STD_ITEM;
inherit M_LEVELABLE;

nosave private string __Trophy = "";

int is_trophy() {
    return 1;
}

private void update_trophy() {
    int level = query_level();
    string article = "a ";
    string last;
    string *words;

    if (!sizeof(__Trophy)) {
        return;
    }
    if (level < 1) {
        level = 1;
    }
    if (member_array(__Trophy[0..0], ({ "a", "e", "i", "o", "u" })) > -1) {
        article = "an ";
    }
    words = explode(__Trophy, " ");
    last = words[<1];
    set_value(level * 3 + 3);
    set_name(__Trophy);
    set_short(article + __Trophy);
    set_long(
        capitalize(article) + __Trophy + " taken from a creature."
    );
    set_id(({ __Trophy, last }));
}

void set_trophy(string name, int level) {
    if (!stringp(name) || !sizeof(name)) {
        error("Bad argument 1 to trophy->set_trophy");
    }
    __Trophy = name;
    levelable::set_level(level);
    update_trophy();
}

void set_level(int l) {
    levelable::set_level(l);
    update_trophy();
}

mixed *query_autoload_data() {
    return ({ __Trophy, query_level() });
}

void restore_autoload(mixed *data) {
    if (!arrayp(data) || sizeof(data) != 2) {
        handle_remove();
        return;
    }
    if (!stringp(data[0]) || !sizeof(data[0]) || !intp(data[1])) {
        handle_remove();
        return;
    }
    set_trophy(data[0], data[1]);
}

void create() {
    ::create();
    set_autoload(1);
    set_name("trophy");
    set_id(({ "trophy" }));
    set_short("a trophy");
    set_long("A trophy.");
}
