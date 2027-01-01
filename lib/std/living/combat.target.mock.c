inherit "/std/shadow.c";

// combat target: negative protection guarantees damage, and it can destruct
// the shadowed target mid-combat

nosave private int __Destruct = 0;

// when set, the shadowed object is destructed the next time it takes damage
void set_destruct(int n) {
    __Destruct = n;
}

// override from /std/living/protection.c
int query_protection() {
    return -1000;
}

// override from /std/living/body.c
varargs int handle_damage(int damage, string limb) {
    if (__Destruct) {
        destruct(query_shadow());
        return damage;
    }
    return /** @type {STD_NPC} */ (query_shadow())->handle_damage(damage, limb);
}
