/*
Copyright (C) 1997-2001 Id Software, Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

*/
#include "g_local.h"
#include "m_player.h"

extern void bfg_think(edict_t* self);


char* ClientTeam(edict_t* ent)
{
	char* p;
	static char	value[512];

	value[0] = 0;

	if (!ent->client)
		return value;

	strcpy(value, Info_ValueForKey(ent->client->pers.userinfo, "skin"));
	p = strchr(value, '/');
	if (!p)
		return value;

	if ((int)(dmflags->value) & DF_MODELTEAMS)
	{
		*p = 0;
		return value;
	}

	// if ((int)(dmflags->value) & DF_SKINTEAMS)
	return ++p;
}

qboolean OnSameTeam(edict_t* ent1, edict_t* ent2)
{
	char	ent1Team[512];
	char	ent2Team[512];

	if (!((int)(dmflags->value) & (DF_MODELTEAMS | DF_SKINTEAMS)))
		return false;

	strcpy(ent1Team, ClientTeam(ent1));
	strcpy(ent2Team, ClientTeam(ent2));

	if (strcmp(ent1Team, ent2Team) == 0)
		return true;
	return false;
}


void SelectNextItem(edict_t* ent, int itflags)
{
	gclient_t* cl;
	int			i, index;
	gitem_t* it;

	cl = ent->client;

	if (cl->chase_target) {
		ChaseNext(ent);
		return;
	}

	// scan  for the next valid one
	for (i = 1; i <= MAX_ITEMS; i++)
	{
		index = (cl->pers.selected_item + i) % MAX_ITEMS;
		if (!cl->pers.inventory[index])
			continue;
		it = &itemlist[index];
		if (!it->use)
			continue;
		if (!(it->flags & itflags))
			continue;

		cl->pers.selected_item = index;
		return;
	}

	cl->pers.selected_item = -1;
}

void SelectPrevItem(edict_t* ent, int itflags)
{
	gclient_t* cl;
	int			i, index;
	gitem_t* it;

	cl = ent->client;

	if (cl->chase_target) {
		ChasePrev(ent);
		return;
	}

	// scan  for the next valid one
	for (i = 1; i <= MAX_ITEMS; i++)
	{
		index = (cl->pers.selected_item + MAX_ITEMS - i) % MAX_ITEMS;
		if (!cl->pers.inventory[index])
			continue;
		it = &itemlist[index];
		if (!it->use)
			continue;
		if (!(it->flags & itflags))
			continue;

		cl->pers.selected_item = index;
		return;
	}

	cl->pers.selected_item = -1;
}

void ValidateSelectedItem(edict_t* ent)
{
	gclient_t* cl;

	cl = ent->client;

	if (cl->pers.inventory[cl->pers.selected_item])
		return;		// valid

	SelectNextItem(ent, -1);
}


//=================================================================================

/*
==================
Cmd_Give_f

Give items to a client
==================
*/
void Cmd_Give_f(edict_t* ent)
{
	char* name;
	gitem_t* it;
	int			index;
	int			i;
	qboolean	give_all;
	edict_t* it_ent;

	if (deathmatch->value && !sv_cheats->value)
	{
		gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
		return;
	}

	name = gi.args();

	if (Q_stricmp(name, "all") == 0)
		give_all = true;
	else
		give_all = false;

	if (give_all || Q_stricmp(gi.argv(1), "health") == 0)
	{
		if (gi.argc() == 3)
			ent->health = atoi(gi.argv(2));
		else
			ent->health = ent->max_health;
		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "weapons") == 0)
	{
		for (i = 0; i < game.num_items; i++)
		{
			it = itemlist + i;
			if (!it->pickup)
				continue;
			if (!(it->flags & IT_WEAPON))
				continue;
			ent->client->pers.inventory[i] += 1;
		}
		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "ammo") == 0)
	{
		for (i = 0; i < game.num_items; i++)
		{
			it = itemlist + i;
			if (!it->pickup)
				continue;
			if (!(it->flags & IT_AMMO))
				continue;
			Add_Ammo(ent, it, 1000);
		}
		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "armor") == 0)
	{
		gitem_armor_t* info;

		it = FindItem("Jacket Armor");
		ent->client->pers.inventory[ITEM_INDEX(it)] = 0;

		it = FindItem("Combat Armor");
		ent->client->pers.inventory[ITEM_INDEX(it)] = 0;

		it = FindItem("Body Armor");
		info = (gitem_armor_t*)it->info;
		ent->client->pers.inventory[ITEM_INDEX(it)] = info->max_count;

		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "Power Shield") == 0)
	{
		it = FindItem("Power Shield");
		it_ent = G_Spawn();
		it_ent->classname = it->classname;
		SpawnItem(it_ent, it);
		Touch_Item(it_ent, ent, NULL, NULL);
		if (it_ent->inuse)
			G_FreeEdict(it_ent);

		if (!give_all)
			return;
	}

	if (give_all)
	{
		for (i = 0; i < game.num_items; i++)
		{
			it = itemlist + i;
			if (!it->pickup)
				continue;
			if (it->flags & (IT_ARMOR | IT_WEAPON | IT_AMMO))
				continue;
			ent->client->pers.inventory[i] = 1;
		}
		return;
	}

	it = FindItem(name);
	if (!it)
	{
		name = gi.argv(1);
		it = FindItem(name);
		if (!it)
		{
			gi.cprintf(ent, PRINT_HIGH, "unknown item\n");
			return;
		}
	}

	if (!it->pickup)
	{
		gi.cprintf(ent, PRINT_HIGH, "non-pickup item\n");
		return;
	}

	index = ITEM_INDEX(it);

	if (it->flags & IT_AMMO)
	{
		if (gi.argc() == 3)
			ent->client->pers.inventory[index] = atoi(gi.argv(2));
		else
			ent->client->pers.inventory[index] += it->quantity;
	}
	else
	{
		it_ent = G_Spawn();
		it_ent->classname = it->classname;
		SpawnItem(it_ent, it);
		Touch_Item(it_ent, ent, NULL, NULL);
		if (it_ent->inuse)
			G_FreeEdict(it_ent);
	}
}


/*
==================
Cmd_God_f

Sets client to godmode

argv(0) god
==================
*/
void Cmd_God_f(edict_t* ent)
{
	char* msg;

	if (deathmatch->value && !sv_cheats->value)
	{
		gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
		return;
	}

	ent->flags ^= FL_GODMODE;
	if (!(ent->flags & FL_GODMODE))
		msg = "godmode OFF\n";
	else
		msg = "godmode ON\n";

	gi.cprintf(ent, PRINT_HIGH, msg);
}


/*
==================
Cmd_Notarget_f

Sets client to notarget

argv(0) notarget
==================
*/
void Cmd_Notarget_f(edict_t* ent)
{
	char* msg;

	if (deathmatch->value && !sv_cheats->value)
	{
		gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
		return;
	}

	ent->flags ^= FL_NOTARGET;
	if (!(ent->flags & FL_NOTARGET))
		msg = "notarget OFF\n";
	else
		msg = "notarget ON\n";

	gi.cprintf(ent, PRINT_HIGH, msg);
}


/*
==================
Cmd_Noclip_f

argv(0) noclip
==================
*/
void Cmd_Noclip_f(edict_t* ent)
{
	char* msg;

	if (deathmatch->value && !sv_cheats->value)
	{
		gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
		return;
	}

	if (ent->movetype == MOVETYPE_NOCLIP)
	{
		ent->movetype = MOVETYPE_WALK;
		msg = "noclip OFF\n";
	}
	else
	{
		ent->movetype = MOVETYPE_NOCLIP;
		msg = "noclip ON\n";
	}

	gi.cprintf(ent, PRINT_HIGH, msg);
}


/*
==================
Cmd_Use_f

Use an inventory item
==================
*/
void Cmd_Use_f(edict_t* ent)
{
	int			index;
	gitem_t* it;
	char* s;

	s = gi.args();
	it = FindItem(s);
	if (!it)
	{
		gi.cprintf(ent, PRINT_HIGH, "unknown item: %s\n", s);
		return;
	}
	if (!it->use)
	{
		gi.cprintf(ent, PRINT_HIGH, "Item is not usable.\n");
		return;
	}
	index = ITEM_INDEX(it);
	if (!ent->client->pers.inventory[index])
	{
		gi.cprintf(ent, PRINT_HIGH, "Out of item: %s\n", s);
		return;
	}

	it->use(ent, it);
}


/*
==================
Cmd_Drop_f

Drop an inventory item
==================
*/
void Cmd_Drop_f(edict_t* ent)
{
	int			index;
	gitem_t* it;
	char* s;

	s = gi.args();
	it = FindItem(s);
	if (!it)
	{
		gi.cprintf(ent, PRINT_HIGH, "unknown item: %s\n", s);
		return;
	}
	if (!it->drop)
	{
		gi.cprintf(ent, PRINT_HIGH, "Item is not dropable.\n");
		return;
	}
	index = ITEM_INDEX(it);
	if (!ent->client->pers.inventory[index])
	{
		gi.cprintf(ent, PRINT_HIGH, "Out of item: %s\n", s);
		return;
	}

	it->drop(ent, it);
}


/*
=================
Cmd_Inven_f
=================
*/
void Cmd_Inven_f(edict_t* ent)
{
	int			i;
	gclient_t* cl;

	cl = ent->client;

	cl->showscores = false;
	cl->showhelp = false;
	cl->showplp = false;
	cl->showplptimes = false;

	if (cl->showinventory)
	{
		cl->showinventory = false;
		return;
	}

	cl->showinventory = true;

	gi.WriteByte(svc_inventory);
	for (i = 0; i < MAX_ITEMS; i++)
	{
		gi.WriteShort(cl->pers.inventory[i]);
	}
	gi.unicast(ent, true);
}

/*
=================
Cmd_InvUse_f
=================
*/
void Cmd_InvUse_f(edict_t* ent)
{
	gitem_t* it;

	ValidateSelectedItem(ent);

	if (ent->client->pers.selected_item == -1)
	{
		gi.cprintf(ent, PRINT_HIGH, "No item to use.\n");
		return;
	}

	it = &itemlist[ent->client->pers.selected_item];
	if (!it->use)
	{
		gi.cprintf(ent, PRINT_HIGH, "Item is not usable.\n");
		return;
	}
	it->use(ent, it);
}

/*
=================
Cmd_WeapPrev_f
=================
*/
void Cmd_WeapPrev_f(edict_t* ent)
{
	gclient_t* cl;
	int			i, index;
	gitem_t* it;
	int			selected_weapon;

	cl = ent->client;

	if (!cl->pers.weapon)
		return;

	selected_weapon = ITEM_INDEX(cl->pers.weapon);

	// scan  for the next valid one
	for (i = 1; i <= MAX_ITEMS; i++)
	{
		index = (selected_weapon + i) % MAX_ITEMS;
		if (!cl->pers.inventory[index])
			continue;
		it = &itemlist[index];
		if (!it->use)
			continue;
		if (!(it->flags & IT_WEAPON))
			continue;
		it->use(ent, it);
		if (cl->pers.weapon == it)
			return;	// successful
	}
}

/*
=================
Cmd_WeapNext_f
=================
*/
void Cmd_WeapNext_f(edict_t* ent)
{
	gclient_t* cl;
	int			i, index;
	gitem_t* it;
	int			selected_weapon;

	cl = ent->client;

	if (!cl->pers.weapon)
		return;

	selected_weapon = ITEM_INDEX(cl->pers.weapon);

	// scan  for the next valid one
	for (i = 1; i <= MAX_ITEMS; i++)
	{
		index = (selected_weapon + MAX_ITEMS - i) % MAX_ITEMS;
		if (!cl->pers.inventory[index])
			continue;
		it = &itemlist[index];
		if (!it->use)
			continue;
		if (!(it->flags & IT_WEAPON))
			continue;
		it->use(ent, it);
		if (cl->pers.weapon == it)
			return;	// successful
	}
}

/*
=================
Cmd_WeapLast_f
=================
*/
void Cmd_WeapLast_f(edict_t* ent)
{
	gclient_t* cl;
	int			index;
	gitem_t* it;

	cl = ent->client;

	if (!cl->pers.weapon || !cl->pers.lastweapon)
		return;

	index = ITEM_INDEX(cl->pers.lastweapon);
	if (!cl->pers.inventory[index])
		return;
	it = &itemlist[index];
	if (!it->use)
		return;
	if (!(it->flags & IT_WEAPON))
		return;
	it->use(ent, it);
}

/*
=================
Cmd_InvDrop_f
=================
*/
void Cmd_InvDrop_f(edict_t* ent)
{
	gitem_t* it;

	ValidateSelectedItem(ent);

	if (ent->client->pers.selected_item == -1)
	{
		gi.cprintf(ent, PRINT_HIGH, "No item to drop.\n");
		return;
	}

	it = &itemlist[ent->client->pers.selected_item];
	if (!it->drop)
	{
		gi.cprintf(ent, PRINT_HIGH, "Item is not dropable.\n");
		return;
	}
	it->drop(ent, it);
}

/*
=================
Cmd_Kill_f
=================
*/
void Cmd_Kill_f(edict_t* ent)
{
	if ((level.time - ent->client->respawn_time) < 5)
		return;
	ent->flags &= ~FL_GODMODE;
	ent->health = 0;
	meansOfDeath = MOD_SUICIDE;
	player_die(ent, ent, ent, 100000, vec3_origin);
}

/*
=================
Cmd_PutAway_f
=================
*/
void Cmd_PutAway_f(edict_t* ent)
{
	ent->client->showscores = false;
	ent->client->showhelp = false;
	ent->client->showinventory = false;
	ent->client->showplp = false;
	ent->client->showplptimes = false;
}


int PlayerSort(void const* a, void const* b)
{
	int		anum, bnum;

	anum = *(int*)a;
	bnum = *(int*)b;

	anum = game.clients[anum].ps.stats[STAT_FRAGS];
	bnum = game.clients[bnum].ps.stats[STAT_FRAGS];

	if (anum < bnum)
		return -1;
	if (anum > bnum)
		return 1;
	return 0;
}

/*
=================
Cmd_Players_f
=================
*/
void Cmd_Players_f(edict_t* ent)
{
	int		i;
	int		count;
	char	small[64];
	char	large[1280];
	int		index[256];

	count = 0;
	for (i = 0; i < maxclients->value; i++)
		if (game.clients[i].pers.connected)
		{
			index[count] = i;
			count++;
		}

	// sort by frags
	qsort(index, count, sizeof(index[0]), PlayerSort);

	// print information
	large[0] = 0;

	for (i = 0; i < count; i++)
	{
		Com_sprintf(small, sizeof(small), "%3i %s\n",
			game.clients[index[i]].ps.stats[STAT_FRAGS],
			game.clients[index[i]].pers.netname);
		if (strlen(small) + strlen(large) > sizeof(large) - 100)
		{	// can't print all of them in one packet
			strcat(large, "...\n");
			break;
		}
		strcat(large, small);
	}

	gi.cprintf(ent, PRINT_HIGH, "%s\n%i players\n", large, count);
}

/*
=================
Cmd_Wave_f
=================
*/
void Cmd_Wave_f(edict_t* ent)
{
	int		i;

	i = atoi(gi.argv(1));

	// can't wave when ducked
	if (ent->client->ps.pmove.pm_flags & PMF_DUCKED)
		return;

	if (ent->client->anim_priority > ANIM_WAVE)
		return;

	ent->client->anim_priority = ANIM_WAVE;

	switch (i)
	{
	case 0:
		gi.cprintf(ent, PRINT_HIGH, "flipoff\n");
		ent->s.frame = FRAME_flip01 - 1;
		ent->client->anim_end = FRAME_flip12;
		break;
	case 1:
		gi.cprintf(ent, PRINT_HIGH, "salute\n");
		ent->s.frame = FRAME_salute01 - 1;
		ent->client->anim_end = FRAME_salute11;
		break;
	case 2:
		gi.cprintf(ent, PRINT_HIGH, "taunt\n");
		ent->s.frame = FRAME_taunt01 - 1;
		ent->client->anim_end = FRAME_taunt17;
		break;
	case 3:
		gi.cprintf(ent, PRINT_HIGH, "wave\n");
		ent->s.frame = FRAME_wave01 - 1;
		ent->client->anim_end = FRAME_wave11;
		break;
	case 4:
	default:
		gi.cprintf(ent, PRINT_HIGH, "point\n");
		ent->s.frame = FRAME_point01 - 1;
		ent->client->anim_end = FRAME_point12;
		break;
	}
}

/*
==================
Cmd_Say_f
==================
*/
void Cmd_Say_f(edict_t* ent, qboolean team, qboolean arg0)
{
	int		i, j;
	edict_t* other;
	char* p;
	char	text[2048];
	gclient_t* cl;

	if (gi.argc() < 2 && !arg0)
		return;

	if (!((int)(dmflags->value) & (DF_MODELTEAMS | DF_SKINTEAMS)))
		team = false;

	if (team)
		Com_sprintf(text, sizeof(text), "(%s): ", ent->client->pers.netname);
	else
		Com_sprintf(text, sizeof(text), "%s: ", ent->client->pers.netname);

	if (arg0)
	{
		strcat(text, gi.argv(0));
		strcat(text, " ");
		strcat(text, gi.args());
	}
	else
	{
		p = gi.args();

		if (*p == '"')
		{
			p++;
			p[strlen(p) - 1] = 0;
		}
		strcat(text, p);
	}

	// don't let text be too long for malicious reasons
	if (strlen(text) > 150)
		text[150] = 0;

	strcat(text, "\n");

	if (flood_msgs->value) {
		cl = ent->client;

		if (level.time < cl->flood_locktill) {
			gi.cprintf(ent, PRINT_HIGH, "You can't talk for %d more seconds\n",
				(int)(cl->flood_locktill - level.time));
			return;
		}
		i = cl->flood_whenhead - flood_msgs->value + 1;
		if (i < 0)
			i = (sizeof(cl->flood_when) / sizeof(cl->flood_when[0])) + i;
		if (cl->flood_when[i] &&
			level.time - cl->flood_when[i] < flood_persecond->value) {
			cl->flood_locktill = level.time + flood_waitdelay->value;
			gi.cprintf(ent, PRINT_CHAT, "Flood protection:  You can't talk for %d seconds.\n",
				(int)flood_waitdelay->value);
			return;
		}
		cl->flood_whenhead = (cl->flood_whenhead + 1) %
			(sizeof(cl->flood_when) / sizeof(cl->flood_when[0]));
		cl->flood_when[cl->flood_whenhead] = level.time;
	}

	if (dedicated->value)
		gi.cprintf(NULL, PRINT_CHAT, "%s", text);

	for (j = 1; j <= game.maxclients; j++)
	{
		other = &g_edicts[j];
		if (!other->inuse)
			continue;
		if (!other->client)
			continue;
		if (team)
		{
			if (!OnSameTeam(ent, other))
				continue;
		}
		gi.cprintf(other, PRINT_CHAT, "%s", text);
	}
}

void Cmd_PlayerList_f(edict_t* ent)
{
	int i;
	char st[80];
	char text[1400];
	edict_t* e2;

	// connect time, ping, score, name
	*text = 0;
	for (i = 0, e2 = g_edicts + 1; i < maxclients->value; i++, e2++) {
		if (!e2->inuse)
			continue;

		sprintf(st, "%02d:%02d %4d %3d %s%s\n",
			(level.framenum - e2->client->resp.enterframe) / 600,
			((level.framenum - e2->client->resp.enterframe) % 600) / 10,
			e2->client->ping,
			e2->client->resp.score,
			e2->client->pers.netname,
			e2->client->resp.spectator ? " (spectator)" : "");
		if (strlen(text) + strlen(st) > sizeof(text) - 50) {
			sprintf(text + strlen(text), "And more...\n");
			gi.cprintf(ent, PRINT_HIGH, "%s", text);
			return;
		}
		strcat(text, st);
	}
	gi.cprintf(ent, PRINT_HIGH, "%s", text);
}






/*
CUSTOM COMMANDS
*/
void Cmd_WheremI_f(edict_t* self) {
	if (!self) return;
	char* name;
	name = gi.args();
	gi.centerprintf(self, "[%s] I am at... \nX: %f \nY: %f \nZ: %f \n", name, self->s.origin[0], self->s.origin[1], self->s.origin[2]);
}

void orbit_think(edict_t* self) {
	vec3_t forward, right, up = { 0,0,1 };
	if (!self || !self->owner || !self->owner->client)return;
	forward[2] = 0;
	right[2] = 0;
	VectorNormalize2(forward, forward);
	VectorNormalize2(right, right);
	VectorCopy(self->owner->s.origin, self->s.origin);
	VectorMA(self->s.origin, 16, forward, self->s.origin);
	VectorMA(self->s.origin, 16, right, self->s.origin);
	VectorMA(self->s.origin, 10, up, self->s.origin);

	bfg_think(self);

	self->nextthink = level.time + FRAMETIME;
}

void Cmd_Spawn_orbit_f(edict_t* parent) {
	edict_t* self;
	if (!parent) return;
	self = G_Spawn();

	VectorCopy(parent->s.origin, self->s.origin);
	self->movetype = MOVETYPE_FLY;
	self->solid = SOLID_NOT;
	self->s.effects != EF_GRENADE;
	// self->s.renderfx |= RF_SHELL_GREEN; (bit-wise OR equal) :: bit flags (int renderfx)
	// surf->flags & SURF_SKY :: if surface sky flag is set (hex 0x4)
	VectorClear(self->mins);
	VectorClear(self->maxs);
	self->model = gi.modelindex("models/objects/grendare/tris.md2");
	self->owner = parent;
	self->nextthink = level.time + FRAMETIME;
	self->think = orbit_think;
	self->dmg_radius = 16;

}


void Cmd_Grapple_f(edict_t* parent) {
	if (!parent || !parent->client) return;
	vec3_t offset, forward, right, start, end, traceTarget, _distance;
	int SPEED = 800;
	VectorSet(offset, 8, 8, parent->viewheight - 8);
	AngleVectors(parent->client->v_angle, forward, right, NULL);

	if (parent->client->pers.hand == LEFT_HANDED)
		offset[1] *= -1;
	else if (parent->client->pers.hand == CENTER_HANDED)
		offset[1] = 0;

	G_ProjectSource(parent->s.origin, offset, forward, right, start);

	VectorMA(start, 2048, forward, end);
	trace_t tr = gi.trace(start, NULL, NULL, end, parent, MASK_SHOT);
	if (tr.fraction == 1.0f || (tr.surface && tr.surface->flags & SURF_SKY)) {
		// gi.centerprintf(parent, "No surface found");
		return;
	}

	VectorCopy(tr.endpos, traceTarget);
	vec3_t pullDir;
	VectorSubtract(traceTarget, parent->s.origin, pullDir);
	VectorNormalize(pullDir);

	// gi.centerprintf(parent, "Grapple!");
	// IF GRAPPLE BOOST	
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	if (plp->plp_flags & PLP_JUMPBOOST) {
		// gi.centerprintf(parent, "Grapple | Boost ON");
		SPEED *= 1.75;
	}
	VectorScale(pullDir, SPEED, parent->velocity);

	// gi.centerprintf(parent, "Player Coords: (%f, %f, %f)", parent->s.origin[0], parent->s.origin[1], parent->s.origin[2]);
	// gi.centerprintf(parent, "Project Source: (%f, %f, %f)", start[0], start[1], start[2]);
}

void Cmd_JumpBack_f(edict_t* parent) {
	// edict_t* self;
	if (!parent || !parent->client) return;
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	if (!plp->plpCanJumpBack) return; // DONT JUMP BACK IF [IN-AIR]
	vec3_t forward;
	vec3_t angles;
	VectorCopy(parent->client->v_angle, angles);
	AngleVectors(angles, forward, NULL, NULL);
	forward[2] = 0.0f;
	VectorNormalize(forward);
	float speed = 300.0f;
	// IF JUMP BOOST	
	if (plp->plp_flags & PLP_JUMPBOOST) {
		// gi.centerprintf(parent, "Double Jump | Boost ON");
		speed *= 1.75;
	}

	// gi.centerprintf(parent, "Velocity: (%f, %f, %f) | Speed: (%f)", forward[0], forward[1], forward[2], speed);
	parent->velocity[0] -= forward[0] * speed * 1.5;
	parent->velocity[1] -= forward[1] * speed * 1.5;
	parent->velocity[2] += speed * 0.75;
}

void Cmd_JumpForward_f(edict_t* parent) {
	// edict_t* self;
	if (!parent || !parent->client) return;
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	if (!plp->plpCanJumpBack) return; // DONT JUMP BACK IF [IN-AIR]
	vec3_t forward;
	vec3_t angles;
	VectorCopy(parent->client->v_angle, angles);
	AngleVectors(angles, forward, NULL, NULL);
	forward[2] = 0.0f;
	VectorNormalize(forward);
	float speed = 300.0f;
	// IF JUMP BOOST	
	if (plp->plp_flags & PLP_JUMPBOOST) {
		// gi.centerprintf(parent, "Double Jump | Boost ON");
		speed *= 1.75;
	}

	// gi.centerprintf(parent, "Velocity: (%f, %f, %f) | Speed: (%f)", forward[0], forward[1], forward[2], speed);
	parent->velocity[0] += forward[0] * speed * 1.5;
	parent->velocity[1] += forward[1] * speed * 1.5;
	parent->velocity[2] += speed * 0.75;
}
void Cmd_DoubleJump_f(edict_t* parent) {
	// edict_t* self;
	if (!parent || !parent->client) return;
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	// IF COUNTER IS MAX (CANNOT ADD)
	if (plp->plpJumpCounter >= plp->plpMaxJump) {
		return; // don't activate if counter is at max
	}
	vec3_t up;
	vec3_t angles;
	VectorCopy(parent->client->v_angle, angles);
	AngleVectors(angles, NULL, NULL, up);
	float speed = 300.0f;
	// IF JUMP BOOST	
	if (plp->plp_flags & PLP_JUMPBOOST) {
		gi.centerprintf(parent, "Double Jump | Boost ON");
		speed *= 1.75;
	}

	// ADD TO COUNTER
	plp->plpJumpCounter += 1;

	// gi.centerprintf(parent, "Velocity: (%f, %f, %f) | Speed: (%f)", up[0], up[1], up[2], speed);
	parent->velocity[2] += up[2] * speed;
}
void Cmd_PLPFlags_f(edict_t* parent) {
	// edict_t* self;
	if (!parent || !parent->client) return;
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	gi.centerprintf(parent, ":: FLAGS :: \nSPEED (%s) | JUMP (%s) | \nWALLCLIMB (%s) | SLOW (%s) | \nGRAPPLE (%s) | IMMUNITY (%s) | \nDOUBLEPOWER (%s)",
		plp->plp_flags & PLP_SPEEDBOOST ? "YES" : "NO",
		plp->plp_flags & PLP_JUMPBOOST ? "YES" : "NO",
		plp->plp_flags & PLP_WALLCLIMB ? "YES" : "NO",
		plp->plp_flags & PLP_SLOWTIME ? "YES" : "NO",
		plp->plp_flags & PLP_GRAPPLEFAST ? "YES" : "NO",
		plp->plp_flags & PLP_IMMUNITY ? "YES" : "NO",
		plp->plp_flags & PLP_DOUBLEPOWER ? "YES" : "NO"
	);
}
void Cmd_ToggleClimb_f(edict_t* parent) {
	// edict_t* self;
	if (!parent || !parent->client) return;
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	plp->plp_flags |= PLP_WALLCLIMB;
}

void PowerupToggle(edict_t* parent, char* choice) {
	if (!parent || !parent->client) { return; }
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	qboolean setAllTrue = false;
	qboolean setAllFalse = false;
	int time = 1000; // Duration of powerup
	if (plp->plp_flags & PLP_DOUBLEPOWER) {
		time = 2000;
	}

	if (Q_stricmp(choice, "allY") == 0) {
		setAllTrue = true;
	}
	if (Q_stricmp(choice, "allN") == 0) {
		setAllFalse = true;
	}

	if (setAllTrue) { gi.centerprintf(parent, "ADD [ALL] Powerups"); }
	if (setAllFalse) { gi.centerprintf(parent, "Remove [ALL] Powerups"); }
	// [1] SPEED powerup
	if (setAllTrue || Q_stricmp(choice, "speed") == 0) {
		plp->plp_flags |= PLP_SPEEDBOOST;	// ADD FLAG
		plp->plpcd_SPEEDBOOST = time;		// SET FLAG COUNTDOWN
		plp->plpSpeedBoost = 1800;
	}
	else if (setAllFalse) {
		plp->plp_flags &= ~PLP_SPEEDBOOST;
		plp->plpcd_SPEEDBOOST = 0;
		plp->plpSpeedBoost = 0;
	}
	// [2] JUMP powerup
	if (setAllTrue || Q_stricmp(choice, "jump") == 0) {
		plp->plp_flags |= PLP_JUMPBOOST;	// ADD FLAG
		plp->plpcd_JUMPBOOST = time;		// SET FLAG COUNTDOWN
	}
	else if (setAllFalse) {
		plp->plp_flags &= ~PLP_JUMPBOOST;
		plp->plpcd_JUMPBOOST = 0;
	}
	// [ ] WALLCLIMB powerup
	if (setAllTrue || Q_stricmp(choice, "climb") == 0) {
		plp->plp_flags |= PLP_WALLCLIMB;
	}
	else if (setAllFalse) {
		plp->plp_flags &= ~PLP_WALLCLIMB;
	}
	// [3] SLOWTIME powerup
	if (setAllTrue || Q_stricmp(choice, "slowtime") == 0) {
		plp->plp_flags |= PLP_SLOWTIME;	// ADD FLAG
		plp->plpcd_SLOWTIME = time;		// SET FLAG COUNTDOWN
	}
	else if (setAllFalse) {
		plp->plp_flags &= ~PLP_SLOWTIME;
		plp->plpcd_SLOWTIME = 0;
	}
	// [4] GRAPPLEFAST powerup
	if (setAllTrue || Q_stricmp(choice, "grapple") == 0) {
		plp->plp_flags |= PLP_GRAPPLEFAST;	// ADD FLAG
		plp->plpcd_GRAPPLEFAST = time;		// SET FLAG COUNTDOWN
	}
	else if (setAllFalse) {
		plp->plp_flags &= ~PLP_GRAPPLEFAST;
		plp->plpcd_GRAPPLEFAST = 0;
	}
	// [5] JUMPCOUNTER powerup
	if (setAllTrue || Q_stricmp(choice, "jumpcounter") == 0) {
		plp->plp_flags |= PLP_JUMPCOUNTER;	// ADD FLAG
		plp->plpcd_JUMPCOUNTER = time;		// SET FLAG COUNTDOWN
	}
	else if (setAllFalse) {
		plp->plp_flags &= ~PLP_JUMPCOUNTER;
		plp->plpcd_JUMPCOUNTER = 0;
	}
	// [6] IMMUNITY powerup
	if (setAllTrue || Q_stricmp(choice, "immunity") == 0) {
		plp->plp_flags |= PLP_IMMUNITY;	// ADD FLAG
	}
	else if (setAllFalse) {
		plp->plp_flags &= ~PLP_IMMUNITY;
	}
	// [7] DOUBLEPOWER powerup
	if (setAllTrue || Q_stricmp(choice, "doublepower") == 0) {
		plp->plp_flags |= PLP_DOUBLEPOWER;	// ADD FLAG
	}
	else if (setAllFalse) {
		plp->plp_flags &= ~PLP_DOUBLEPOWER;
	}

}

void Cmd_PowerupToggle_f(edict_t* parent) {
	if (!parent || !parent->client) { return; }
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	if (plp->plpTimer == -1) {
		// NOT IN GAME
		gi.centerprintf(parent, "Powerups activate only in-game!");
	}
	PowerupToggle(parent, gi.args());
}


void Cmd_PLPStart_f(edict_t* parent) {
	if (!parent || !parent->client) { return; }
	// gi.centerprintf(parent, "Starting Timer!");
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	plp->plpTimer = 0;

}
void Cmd_PLPStop_f(edict_t* parent) {
	if (!parent || !parent->client) { return; }
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	int endTime = plp->plpTimer;
	if (endTime == -1) { return; }
	// ADD TO RUN TIME
	if (plp->plp_run_count < MAX_RUN_LOGS) {
		plp->plp_run_times[plp->plp_run_count] = endTime;
		// gi.centerprintf(parent, "Saved Time [%d] TO LOG [%d]", endTime, plp->plp_run_count);
		plp->plp_run_count++;
	}
	else {
		for (int i = 0; i < MAX_RUN_LOGS - 1; i++) {
			plp->plp_run_times[i] = plp->plp_run_times[i + 1];
		}
		plp->plp_run_times[MAX_RUN_LOGS - 1] = endTime;
	}
	// 
	// gi.centerprintf(parent, "Stopping Time at [%d]", endTime);
	PowerupToggle(parent, "allN");
	plp->plpTimer = -1;
}

void Cmd_PLPTime_f(edict_t* parent) {
	if (!parent || !parent->client) { return; }
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	gi.centerprintf(parent, "(%s) Current Time [%d]!", plp->plpTimer == -1 ? "OFF" : "ON", plp->plpTimer);
}

void Cmd_PLPViewTimes_f(edict_t* parent) {
	// Make this a UI...?
	if (!parent || !parent->client) { return; }
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	int exists = 0;
	for (int i = 0; i < MAX_RUN_LOGS; i++) {
		int time = plp->plp_run_times[i];
		if (time > 0) {
			gi.centerprintf(parent, "[%d] Time = %d!", i, time);
			exists = 1;
		}
	}
	if (exists == 0) {
		gi.centerprintf(parent, "NO RUNS!");
	}
}

void Cmd_PLPStartGame_f(edict_t* parent) {
	// GET PLAYER DATA
	plp_t* plp = &plp_clients[parent - g_edicts - 1];
	if (!plp) { return; }
	if (plp->plpTimer != -1) {
		// GAME ALREADY STARTED
		gi.centerprintf(parent, "Game already started!");
		return;
	}
	gi.centerprintf(parent, "Starting Game!");
	// TP PLAYER
	/*
		START
	*/
	vec3_t startOrigin;
	vec3_t endOrigin;
	int originRoll = rand() % 2;
	if (originRoll == 0) {
		VectorSet(endOrigin, 1601.625, 965.5, 1048.125);
	}
	else if (originRoll == 1) {
		VectorSet(endOrigin, 726.875, 74.5, 920.125);
	}
	/*
	else if (originRoll == 2) {
		VectorSet(endOrigin, 1104.75, 537.876, 472.125);
	}
	*/
	VectorSet(startOrigin, -112.5, 237.875, 664.125);
	VectorCopy(startOrigin, parent->s.origin);
	// START TIMER
	Cmd_PLPStart_f(parent);
	// SPAWN END ITEM
	edict_t* ent;
	gitem_t* item;
	item = FindItem("Pyramid Key");
	if (!item) {
		gi.centerprintf(parent,"Item not found...!");
		return; 
	}
	ent = G_Spawn();
	ent->classname = item->classname;
	ent->item = item;
	VectorCopy(endOrigin, ent->s.origin);
	SpawnItem(ent, item);
	gi.centerprintf(parent,"KEY spawned at: (%f, %f, %f)", ent->s.origin[0], ent->s.origin[1], ent->s.origin[2]);
	// show UI
	parent->client->showplp = true;
}

void Cmd_PLPRandom_f(edict_t* parent) {
	int max;
	if (atoi(gi.args())) {
		max = atoi(gi.args());
	}
	else {
		max = 5;
	}
	int roll = (rand() % max);
	gi.centerprintf(parent, "[0 - %d] Roll: %d",max-1,roll);
}

void Cmd_PLPUI_f(edict_t* ent)
{
	if (ent->client->showplp) {
		ent->client->showplp = false;
		return;
	}

	ent->client->showplp = true;
}
void Cmd_PLPUITimes_f(edict_t* ent)
{
	if (ent->client->showplptimes) {
		ent->client->showplptimes = false;
		return;
	}

	ent->client->showplptimes = true;
}


/*
	PLP
*/

// SPAWN ENEMY


void PLPSG(edict_t* parent)
{
	edict_t* enemy;
	vec3_t  spawn_origin;
	vec3_t  forward, right, up;

	if (!parent || !parent->client) { return; }

	enemy = G_Spawn();

	AngleVectors(parent->client->v_angle, forward, right, up);
	VectorMA(parent->s.origin, 128, forward, spawn_origin);
	spawn_origin[2] += 16;

	VectorCopy(spawn_origin, enemy->s.origin);
	VectorCopy(parent->s.angles, enemy->s.angles);

	enemy->classname = "monster_gladiator";

	ED_CallSpawn(enemy);
	gi.centerprintf(parent, "A Gladiator has spawned!");
}

/*
=================
ClientCommand
=================
*/
void ClientCommand(edict_t* ent)
{
	char* cmd;

	if (!ent->client)
		return;		// not fully in game yet

	cmd = gi.argv(0);

	if (Q_stricmp(cmd, "players") == 0)
	{
		Cmd_Players_f(ent);
		return;
	}
	if (Q_stricmp(cmd, "say") == 0)
	{
		Cmd_Say_f(ent, false, false);
		return;
	}
	if (Q_stricmp(cmd, "say_team") == 0)
	{
		Cmd_Say_f(ent, true, false);
		return;
	}
	if (Q_stricmp(cmd, "score") == 0)
	{
		Cmd_Score_f(ent);
		return;
	}
	if (Q_stricmp(cmd, "help") == 0)
	{
		Cmd_Help_f(ent);
		return;
	}

	if (level.intermissiontime)
		return;

	if (Q_stricmp(cmd, "use") == 0)
		Cmd_Use_f(ent);
	else if (Q_stricmp(cmd, "drop") == 0)
		Cmd_Drop_f(ent);
	else if (Q_stricmp(cmd, "give") == 0)
		Cmd_Give_f(ent);
	else if (Q_stricmp(cmd, "god") == 0)
		Cmd_God_f(ent);
	else if (Q_stricmp(cmd, "notarget") == 0)
		Cmd_Notarget_f(ent);
	else if (Q_stricmp(cmd, "noclip") == 0)
		Cmd_Noclip_f(ent);
	else if (Q_stricmp(cmd, "inven") == 0)
		Cmd_Inven_f(ent);
	else if (Q_stricmp(cmd, "invnext") == 0)
		SelectNextItem(ent, -1);
	else if (Q_stricmp(cmd, "invprev") == 0)
		SelectPrevItem(ent, -1);
	else if (Q_stricmp(cmd, "invnextw") == 0)
		SelectNextItem(ent, IT_WEAPON);
	else if (Q_stricmp(cmd, "invprevw") == 0)
		SelectPrevItem(ent, IT_WEAPON);
	else if (Q_stricmp(cmd, "invnextp") == 0)
		SelectNextItem(ent, IT_POWERUP);
	else if (Q_stricmp(cmd, "invprevp") == 0)
		SelectPrevItem(ent, IT_POWERUP);
	else if (Q_stricmp(cmd, "invuse") == 0)
		Cmd_InvUse_f(ent);
	else if (Q_stricmp(cmd, "invdrop") == 0)
		Cmd_InvDrop_f(ent);
	else if (Q_stricmp(cmd, "weapprev") == 0)
		Cmd_WeapPrev_f(ent);
	else if (Q_stricmp(cmd, "weapnext") == 0)
		Cmd_WeapNext_f(ent);
	else if (Q_stricmp(cmd, "weaplast") == 0)
		Cmd_WeapLast_f(ent);
	else if (Q_stricmp(cmd, "kill") == 0)
		Cmd_Kill_f(ent);
	else if (Q_stricmp(cmd, "putaway") == 0)
		Cmd_PutAway_f(ent);
	else if (Q_stricmp(cmd, "wave") == 0)
		Cmd_Wave_f(ent);
	else if (Q_stricmp(cmd, "playerlist") == 0)
		Cmd_PlayerList_f(ent);
	else if (Q_stricmp(cmd, "wai") == 0)
		Cmd_WheremI_f(ent);
	else if (Q_stricmp(cmd, "spawnorbit") == 0)
		Cmd_Spawn_orbit_f(ent);
	else if (Q_stricmp(cmd, "grapple") == 0)
		Cmd_Grapple_f(ent);
	else if (Q_stricmp(cmd, "jumpback") == 0)
		Cmd_JumpBack_f(ent);
	else if (Q_stricmp(cmd, "jumpforward") == 0)
		Cmd_JumpForward_f(ent);
	else if (Q_stricmp(cmd, "doublejump") == 0)
		Cmd_DoubleJump_f(ent);
	else if (Q_stricmp(cmd, "plpFlags") == 0)
		Cmd_PLPFlags_f(ent);
	else if (Q_stricmp(cmd, "plpPowerup") == 0)
		Cmd_PowerupToggle_f(ent);
	else if (Q_stricmp(cmd, "toggleclimb") == 0)
		Cmd_ToggleClimb_f(ent);
	else if (Q_stricmp(cmd, "plpStart") == 0)
		Cmd_PLPStart_f(ent);
	else if (Q_stricmp(cmd, "plpStop") == 0)
		Cmd_PLPStop_f(ent);
	else if (Q_stricmp(cmd, "plpTime") == 0)
		Cmd_PLPTime_f(ent);
	else if (Q_stricmp(cmd, "plpViewTimes") == 0)
		Cmd_PLPViewTimes_f(ent);
	else if (Q_stricmp(cmd, "plpStartGame") == 0)
		Cmd_PLPStartGame_f(ent);
	else if (Q_stricmp(cmd, "plpRoll") == 0)
		Cmd_PLPRandom_f(ent);
	else if (Q_stricmp(cmd, "plpUI") == 0)
		Cmd_PLPUI_f(ent);
	else if (Q_stricmp(cmd, "plpUITimes") == 0)
		Cmd_PLPUITimes_f(ent);
	else if (Q_stricmp(cmd, "plpSG") == 0)
		PLPSG(ent);
	else	// anything that doesn't match a command will be a chat
		Cmd_Say_f(ent, false, true);
}

