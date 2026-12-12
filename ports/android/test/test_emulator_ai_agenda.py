"""Corruption checks for the installed agenda evidence."""
import unittest

import emulator_ai_agenda as agenda


class AgendaEvidenceTest(unittest.TestCase):
    def test_work_forecast_rejects_another_resident_transit_and_early_call(self):
        title = {"text": "Wes Brook · 40/100"}
        message = {"text": "Phone call\nThey're at work right now.\n\nCurrent routine: At work at THE DIPPER DINER.\n"
                   "Next routine: Today, 12:12 — Lunch at THE SLEEPY INN.\n"
                   "Next phone opportunity: Today, 12:12. Calls require being home with enough energy."}
        button = {"class": "android.widget.Button", "text": "CALL NOW", "enabled": "false"}
        agenda.assert_details([title, message, button], "working")
        for old, new in (("12:12", "12:00"), ("Lunch at", "Commute to"), ("INN", "DINER"),
                         ("at work right now.", "on their way somewhere.")):
            with self.subTest(new=new), self.assertRaises(AssertionError):
                agenda.assert_details([title, {"text": message["text"].replace(old, new)}, button], "working")
        for wrong in ([{"text": "Milo West · 40/100"}, message, button], [title, message, dict(button, enabled="true")]):
            with self.assertRaises(AssertionError):
                agenda.assert_details(wrong, "working")

    def test_phone_requires_full_typed_state_memory_and_start_time(self):
        before = dict(minute=760, lifeDay=2, skill6=0, funds=100, energy=80, food=50, fun=35,
                      social=20, contacts="28377585,40,1,2,730,5", crowdMotion=False, avatarName="Bore")
        after = dict(before, minute=790, skill6=4, energy=78, fun=36, social=32,
                     contacts="28377585,44,2,1,760,5")
        agenda.assert_call(before, after)
        for key, value in (("contacts", "28377585,44,2,1,760,6"), ("contacts", "28377585,44,2,1,790,5"),
                           ("skill6", 0), ("minute", 792), ("crowdMotion", 0), ("funds", 99)):
            with self.subTest(key=key, value=value), self.assertRaises(AssertionError):
                agenda.assert_call(before, dict(after, **{key: value}))
        del after["avatarName"]
        with self.assertRaises(AssertionError):
            agenda.assert_call(before, after)

    def test_requires_named_post_call_arrival_and_time(self):
        ui = [{"text": "Wes Brook"}, {"text": "Today at 13:12, I'll be at work at THE DIPPER DINER.\n\nRelationship: 44/100"}]
        agenda.assert_call_reply(ui)
        for old, new in (("13:12", "13:06"), ("at work", "on the way"), ("DIPPER DINER", "SLEEPY INN")):
            with self.subTest(new=new), self.assertRaises(AssertionError):
                agenda.assert_call_reply([ui[0], {"text": ui[1]["text"].replace(old, new)}])

    def test_station_route_checks_dynamic_occupancy_and_shortest_path(self):
        station = {"object":268,"use_cells":[-1,-1,267,250],"route":[264,265,266,267]}
        collision = {"clear":[263,264,265,266,267,246,247,248,249,250],"walls":[0]*324}
        agenda.validate_station_route(263,station,collision)
        for route in ([267],[264,265,266,265,266,267],[264,265,266,268],[264,265,266,250]):
            with self.assertRaises(AssertionError):
                agenda.validate_station_route(263,dict(station,route=route),collision)
        with self.assertRaises(AssertionError):
            agenda.validate_station_route(263,station,dict(collision,clear=[c for c in collision["clear"] if c!=265]))
        walls = collision["walls"].copy()
        walls[264]=1
        with self.assertRaises(AssertionError):
            agenda.validate_station_route(263,station,dict(collision,walls=walls))

    def test_station_entry_rejects_shortcuts_and_premature_charges(self):
        fixture = {"station": {"route": [264, 246, 247, 248, 249, 267], "use_cells": [-1, -1, 267, 250]},
                   "cleo_cafe": {"x": 497, "y": 418}, "lot": 21, "floor": 0}
        before = dict(insideVenue=False, insideX=-1, insideY=-1, insideLot=-1, roomCell=-1, roomFloor=-1,
                      minute=1005, contacts="27394542,40,5,1,920,3", meetup="1,1234,27394542,27394545,5,1005",
                      meetupsDone=0, energy=80, funds=100)
        ready = dict(before, insideVenue=True, insideX=497, insideY=418, insideLot=21, roomCell=267, roomFloor=0)
        agenda.assert_station(fixture, before, ready)
        for key, value in (("roomCell", 263), ("roomCell", 250), ("minute", 1035), ("roomFloor", 1),
                           ("contacts", "27394542,45,5,2,1005,3"), ("meetupsDone", 1), ("energy", 78)):
            with self.subTest(key=key), self.assertRaises(AssertionError):
                agenda.assert_station(fixture, before, dict(ready, **{key: value}))

    def test_meetup_charge_requires_preserved_topic_and_one_completion(self):
        before = dict(minute=1005, lifeDay=5, roomCell=267, energy=80, fun=35, social=20, skill6=0,
                      contacts="27394542,40,5,1,920,3", meetup="1,1234,27394542,27394545,5,1005", meetupsDone=0)
        after = dict(before, minute=1035, energy=78, fun=36, social=33, skill6=5,
                     contacts="27394542,45,5,2,1005,3", meetup="", meetupsDone=1)
        agenda.assert_meetup(before, after)
        for key, value in (("meetupsDone", 0), ("meetup", before["meetup"]), ("roomCell", 263),
                           ("contacts", "27394542,45,5,3,1005,3")):
            with self.subTest(key=key), self.assertRaises(AssertionError):
                agenda.assert_meetup(before, dict(after, **{key: value}))

    def test_fixture_only_rejects_native_pass(self):
        fixture = dict(source_commit="1" * 40, tested_sources_modified=False)
        host = dict(native_runtime_executed=False, fixture_validated=True)
        agenda.assert_result(fixture, host, fixture_only=True)
        for key in ("passed", "native_runtime_executed"):
            with self.subTest(key=key), self.assertRaises(AssertionError):
                agenda.assert_result(fixture, dict(host, **{key: True}), fixture_only=True)
        with self.assertRaises(AssertionError):
            agenda.assert_result(fixture, host, fixture_only=False)

    def test_native_summary_requires_all_captures_and_matching_provenance(self):
        fixture = dict(source_commit="1" * 40, tested_sources_modified=False)
        labels = ("working", "phone-wait-preview", "busy-cancelled", "lunch", "lunch-cancelled", "phone-wait-complete", "before-call", "call-complete",
                  "call-reloaded", "appointment", "station", "meetup-complete", "meetup-reloaded")
        captures = {label: dict(save={"lifeDay": 2}, buttons={}, screenshot=f"agenda-{label}.png",
                                text=f"agenda-{label}.txt") for label in labels}
        run = dict(fixture_validated=True, native_runtime_executed=True, verified_packaged_commit=fixture["source_commit"],
                   installed_apk_sha256="a" * 64, packaged_apk_sha256="a" * 64, captures=captures)
        agenda.assert_result(fixture, run, fixture_only=False)
        missing = captures.copy()
        del missing["call-reloaded"]
        with self.assertRaises(AssertionError):
            agenda.assert_result(fixture, dict(run, captures=missing), fixture_only=False)
        for key, value in (("verified_packaged_commit", "2"*40), ("installed_apk_sha256", "b"*64)):
            with self.subTest(key=key), self.assertRaises(AssertionError):
                agenda.assert_result(fixture, dict(run, **{key: value}), fixture_only=False)


if __name__ == "__main__":
    unittest.main()
