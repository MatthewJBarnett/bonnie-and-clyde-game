"""Hook of bc/world.py: buildings, interiors, yards and street furniture. The work is done in world_buildings.py."""
from bc import world_buildings


def populate(ctx=None):
    return world_buildings.populate(ctx)
