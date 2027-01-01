---
id: T-0109
title: Places: can a large search be split into several smaller requests?
type: investigation
state: draft
tier: standard
review: planner
created: 2027-01-01
updated: 2027-01-01
depends: [T-0108]
context: []
commits: []
---

## Goal

Find out, with measurements, whether a search the map servers cannot finish (50 km in most
categories ends as "Search too large for the map service") succeeds when it is split into several
smaller requests whose answers are joined, and what that costs. The result is a recommendation,
and a ticket to build it if it holds.

## Context

- Idea of the maintainer on 2027-01-01: two requests one after the other, for 0 to 25 km and for
  25 to 50 km, joined into one list.
- Seen on the device with 0.7.7: Camping within 25 km gave 52 places, yet one of the two servers
  ran into its time limit of 25 s for it, and 50 km failed on both. So the limit is hit by the
  work of the search over the area, not by the number of results.
- Doubts of the planner about the ring, to be tested and not taken as findings: Overpass has no
  filter for a ring; it can be written as a difference of two `around` sets, and then the server
  still works out the inner one. A ring from 25 to 50 km also has three quarters of the area of
  the whole disc. A split by area (for example four boxes around the position, each cut to the
  radius on the device) quarters the area per request and also gives each part its own limit of
  400 results. A split by statement is a third way: several categories ask two statements in one
  request (`queries` in the places code).
- What the app already has: the list of a smaller radius that is complete (`full_km`). Only the
  ring beyond it would have to be fetched.
- Costs to weigh: more requests to public servers that ask for restraint; a longer wait; the
  rounded position goes out more often, to the same servers (no new receiver); the worker and the
  break-off get more states; a part that fails leaves a list that is complete only in places.
- The server's time limit in the request (`[timeout:25]`) and the transfer's limit of 45 s are
  two more knobs; whether a longer limit alone is enough belongs to the measurements.
- Follow-up of the maintainer the same day: with some geometry the ring can be cut into tiles
  that are asked one after the other and added to the list; radii beyond 50 km could then be
  built the same way. To be worked out here: a fixed grid of boxes around the rounded position
  (so a tile asked once never has to be asked again while the position holds), a ring being the
  tiles that touch it and are not there yet, and the device cutting the result to the distance.
  Limits to name with it: the area and so the number of requests grow with the square of the
  radius (100 km is sixteen times the area of 25 km); a category keeps at most 60 places
  (`PTDL_PL_MAX`), so a larger radius only adds something where places are sparse (Camping,
  Culture) and not for Food in a town; what "complete up to" means while tiles are missing.
- T-0108 comes first: without its log lines a failed part cannot be told from a refused one.

## Scope

_What belongs to this ticket, and what explicitly does not._

## Acceptance criteria

- [ ] _An observable result_

## Verification

_How it is checked: commands, what to look at. After the work: what was actually run and what
could not be verified (for example anything that needs the real display)._

## Functional test

_What the maintainer has to try on the device, one "- [ ] ..." each; then: tools/tickets.py test T-0109 pending_

## Log

## Result

