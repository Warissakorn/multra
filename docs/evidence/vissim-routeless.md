# Vissim's vehicles without a route, read for D796 — 2026-12-16

**Not validated.** Source reading for D796 (routeless vehicles circle a loop). Owner, choosing the
behaviour: "วนได้หลายรอบแบบ Vissim". Nothing here changes code.

## 1. Source

PTV Vissim 2025 online help (English), `cgi.ptvgroup.com/vision-help/VISSIM_2025_ENG`, read
2026-12-16. All 991 pages listed in its table of contents (`Data/Tocs/VISSIM_Chunk0.js`–`Chunk23.js`)
were fetched, stripped to text and searched for "without a route", "without route", "without any
routing", "without vehicle route", "lane ends" and "removed from the Vissim network". Page paths below
are under `/Content/`.

## 2. What Vissim states

1. **Which Connector a routeless vehicle takes.** `5_Netzbearbeiten/Strassennetz_Verb_str_Attr.htm`
   (Attributes of connectors, Lane Change tab, *Desired Direction*): "Vehicles without a desired
   direction and vehicle route always drive on the next connector with the criterion All . If no such
   connector exists at the end of the link, these vehicles are removed from the Vissim network."
   The values are All, Right, Left and None.
2. **"Next" means the first one reached.** `5_Netzbearbeiten/Fzgverkehr_Parkpl_Parken_mod.htm`
   (parking), using the same attribute: "the vehicle leaving the parking lot reverses onto the first
   connector it reaches and whose desired direction is All".
3. **A lane that ends.** `5_Netzbearbeiten/Strassennetz_Verb_str_Attr.htm` (*Emergency stop distance*):
   "If a vehicle travels without a vehicle route, the following applies: The vehicle does not have an
   emergency stop position. If a lane ends, the vehicle is removed from the Vissim network. This also
   applies at the end of a lane that leads to another lane, for example when three lanes are merged
   into two lanes".
4. **Routing decisions act only on routeless vehicles.**
   `5_Netzbearbeiten/Fzgverkehr_Routen_RoutenEntsch_mod.htm`: "A routing decision only applies to
   vehicles that have been assigned a vehicle class and that are without any routing information. A
   vehicle already on a route may only accept new routing information after it has passed the 'to
   section'".
5. **PT vehicles stay in the network.** `5_Netzbearbeiten/OeVOeVLinien_modellieren.htm`: after their
   line ends they "By default, they stay within the Vissim network afterwards" and "do not move within
   the network without routes".

## 3. What this means for D796

- Vissim gives a routeless vehicle **no random choice**: it takes the first All Connector it reaches.
  Over a loop whose first Connector reached leads back round, it goes round again, with no limit; it
  leaves only where the first Connector reached leaves the loop, or at a lane end with none.
- This is **not** D42's rule. D42 (owner's choice, 2026-09-24) gives each way out of a lane an equal
  share, and D796 assumed laps would keep it. The equal share is MULTRA's own; the help states none.

## 4. Not stated, searched for

- **Several Connectors from one lane at the same station.** The help names "the next" Connector only;
  no page says which of two reached together is taken.
- **The default Desired Direction** of a new Connector. MULTRA's Connectors have no such attribute;
  reading every MULTRA Connector as All is a mapping choice, not a cited rule.
- **Lane changes by routeless vehicles.** No page says whether they change lanes freely (and so reach
  another lane's Connectors). MULTRA's free walk keeps the lane (SIMULATION.md, legacy routeless inputs).
- **Vehicles going round a loop for good.** No page states a lap limit or a removal on a loop; only
  the lane-end and diffusion-time removals above.
