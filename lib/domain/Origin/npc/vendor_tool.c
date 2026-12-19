#include "origin.h"

inherit STD_VENDOR;

void create() {
    ::create();
    set_name("R-1001010");
    set_id(({
        "synthetic creature",
        "synthetic",
        "creature",
        "vendor",
        "tool vendor",
    }));
    set_short("a tool-laden synthetic creature");
    set_long("A creature seemingly constructed of synthetic components. Its long torso is hung with racks of picks, hatchets and pry bars, each held in place by a clamp on its scale-like exoskeleton. Two articulated arms at each end of the structure sort and polish the tools constantly. The creature does not seem to have a discernable head or face.");
    set_species("custodian");

    if (clonep()) {
        query_vendor_inventory()->set_reset(([
            "/std/resource/pickaxe.c": 3,
            "/std/resource/axe.c": 3,
            "/std/resource/prybar.c": 3,
        ]));
    }
    set_vendor_types(({
        "/std/resource/pickaxe.c",
        "/std/resource/axe.c",
        "/std/resource/prybar.c",
    }));
    set_vendor_max_items(10);
    set_vendor_bulk_types(({ STD_RESOURCE, STD_TROPHY }));
    set_vendor_bulk_max(5);
    set_vendor_currency("copper");
}
