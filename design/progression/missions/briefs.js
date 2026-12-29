// Design only. No IDs in this board are saved to a player profile.
// Trader | existing prerequisite | title | locations | proof | CR | why | objective | failure rule
(() => {
  const families=[], jobs=[];
  function family(code,title,decision,work,rows){
    families.push({code,title,decision,work});
    for(const [n,line] of rows.trim().split('\n').entries()){
      const fields=line.trim().split('|');
      if(fields.length!==9)throw Error('Bad brief '+code+' '+(n+1));
      const [trader,gate,name,locations,proof,pay,why,task,retry]=fields;
      jobs.push({id:code+(n+1),family:code,trader,gate,name,route:locations==='*'?[]:locations.split(' '),
        proof,pay:Number(pay),why,task,retry});
    }
  }
  family('K','Hunts','Which fights are worth taking on this route?','Counters',`
M|V1|Open the lane|*|Kill|145|The supply runners keep losing people between stops.|Kill six Hollows of any form across any number of raids.|Each personal kill banks immediately, including on a lost run.
V|I1|Four threats|*|Kill|195|The sentries have only practised against a charge.|Record one Rasp, Venin, Halo and Canker kill.|Use lifetime first kills. No repeats if you are already four for four.
I|M2|Different signals|*|Kill|365|The receiver logs several kinds of interference.|Kill any two different named Horrors. The Choir counts.|A duplicate can still yield a specimen. Keep the first stamp until a new form turns up.
M|I3|Both shores|*|Kill|320|Cases are arriving from the city and the works.|Kill three Hollows in Highcross and three in Blackpine.|Track each district from acceptance. Death never erases a kill.
`);
  family('T','Field signs','Follow a trail or use it to choose a safer route?','Interaction',`
V|M1|Brake marks|HD07 HD09|File|165|Something is hitting the steel shutters at speed.|Compare gouges at Brake testing with a Rasp impact mark at either workshop.|A charge into cover creates fresh evidence. Old gouges also count.
I|V1|Dead lamps|PF06 PE02|File|175|Two optical benches failed during the same shift.|Read both lamp fuses and record which side of the glass is blackened.|Keep each inspection. The second one resolves the comparison in either order.
M|I2|Contaminated linen|HB09 HB05|File|190|The laundry sent back a sealed bundle.|Follow its lot number from Linen transfer to the matching pathology tray.|A duplicate tag stays at the hatch. Another player cannot take the only clue.
V|M3|Heavy tracks|PA04 PA07 PA10|File|270|Ruts leave the timber yard and stop on bare concrete.|Find a hoof print, then match its direction to either a bent rail or a broken chain.|Read a scar after the Ox is gone. No arrival roll is required.
`);
  family('B','Behaviour studies','Do you risk an attack to learn how it works?','Event',`
I|V1|Pressure front|*|File|185|The pulse meter is tripping behind cover.|Observe a Halo discharge from cover and log the impact mark on the wall.|Any target can provoke it. A hit on you never counts as a requirement.
M|I1|Second sample|*|File|155|The clinic needs to separate venom from contact burns.|Examine a spent Venin dart or scan a recently poisoned casualty.|One valid trace ends the job. Never require the raider to get poisoned.
V|M2|Committed|*|File|215|The guards need to know when a Rasp can no longer turn.|Observe a complete rush which misses its target. Record its recovery.|A rush at a patrol also counts. A hit resets only the observation.
I|V3|Two bells|*|File|365|The first pressure wave hid a second peak.|Record both Night Bell waves from one safe position, or collect two isolated peaks over separate sightings.|Save partial peaks. A killed Bell still leaves its personal kill entry.
`);
  family('F','Fresh extraction','Keep a useful dose for the route out or deliver it?','Provenance',`
M|I1|Still warm|*|Extract|180|Preserved stock tells us nothing about decay.|Extract with one exclusive Hollow part found on this run. Any form will do.|Accept either part from any form. Another killer is fine. Imported stock and whorls do not qualify.
V|M2|Two loads|*|Extract|245|The quartermaster needs a comparison between districts.|Bring a local Hollow part out of each district, one trip at a time.|Retain the first district even if the second extraction fails.
I|V3|Interference|*|Extract|285|Something inside the tissue is affecting the dial.|Extract with a circuit and a fresh part from a Halo, the Moth or the Negative.|Bring the circuit from home if you like. Only the organ needs a fresh origin.
M|I4|Large specimen|*|Extract|425|The hollow samples no longer explain the injuries.|Extract either exclusive part from any named Horror.|The first valid extraction completes it. The hunter and carrier may differ.
`);
  family('D','Research trays','Which samples are you willing to surrender?','Counters',`
V|I1|Flexible joint|*|Donate|165|The armour shop needs a joint that holds a load.|Hand in two Rasp parts. Jaws and hocks both fit.|Pay one at a time, from the stash. Keep the first payment through death.
I|M2|Four channels|*|Donate|295|Ion needs an example of each Hollow signal.|Supply one exclusive part from each of the four Hollow forms.|Four labelled sockets. Any one of a pair closes its socket. Keep extra stock.
M|V2|Second opinion|*|Donate|380|Ion found a difference between the four signals. Mara needs a second set.|Fill a second tray with two parts from each Hollow form.|Accept mixed pairs or duplicates. Never use an earlier donation twice.
V|I4|Strong fibres|*|Donate|460|The heavy sling tears at the buckle.|Supply tissue from two different named species. Choose either organ from each.|Keep all species options open. No exact boss, no sale of a whole stack.
`);
  family('L','Diversions','How can you move danger away from the door?','Event',`
I|M1|Loud side|HC02 HC08|World|175|The dispatch hatch opens onto an exposed corridor.|Get a patrol to investigate a sound away from the hatch, then operate it.|A thrown lure, a shot or a machine can draw them. If the route is clear, test the hatch directly.
M|V2|Safe entrance|PB05 PB08|World|225|The burns centre needs a clear approach.|Draw a pursuing Hollow outside the marked approach and shut the entrance behind it.|Killing an obstruction also clears the route. An empty approach needs only the door check.
V|I2|Common enemy|*|File|285|The road patrols are spending ammunition on moving targets.|Witness a militia and Horror exchange from either side of the fight. Log damage in both directions.|A dead patrol with matching strike traces can supply the missing half.
I|M3|False sun|*|File|350|The lamp circuit changes the Moth’s flight path.|Divert a Moth with a flare or restore a different working lamp and record the turn.|If it dies during the turn, bank the course change. Send a lead before pinning this hunt.
`);
  family('S','Quiet passage','What can you leave alive, and when is it worth breaking cover?','Event',`
M|V1|Family entrance|HB03 HB01|World|155|The patient entrance is under observation.|Reach the family desk from the side entrance without triggering the building alarm.|Try again from the courtyard as soon as the alarm clears. Only your own alert counts.
V|I2|Ticket inspection|*|File|295|The Collector reacts to how the line is crossed.|Pass a Toll Collector without shooting him. A paid or a quiet crossing counts.|If someone else kills him, record the spent ticket at the crossing. Never fail on another player's shot.
I|M2|Closed circuit|PH07 PH10|World|245|A live repeater masks the signal Ion is after.|Cut the link and take a reading without bringing the alarm back online.|If someone else cut it, read both panels. If it comes back, either end can isolate it.
M|I3|Unbroken glass|HB11 HB05|World|270|The next courier needs a sealed route into Pathology.|Open either clean entrance and check the lab without breaking glass in the wing.|Start a new attempt at either door. Ignore previous breakage and damage by other actors.
`);
  family('R','Signals','Which source is genuine, and which direction is safer?','World',`
V|M1|Off frequency|PD09 PD11|File|175|A false all-clear sent a crew onto the line.|Take bearings at a signal box and patrol desk. Identify the transmitting cabinet.|Two readings persist. A wrong cabinet gives the direction of the error.
I|V1|Missed call|HT01 HT02 HT03|File|190|Two phone lines share a crossed pair.|Hear a call through to the end and check the exchange code at a different booth.|Keep the code across raids. A dead line has a service tone at the panel.
M|I2|Ward channel|HB08 HB01|File|240|The ambulance and receiving ward are hearing different instructions.|Replay the last ambulance call at Outpatients and choose the matching bed signal.|Show a visual pulse for each sound. A wrong light can be reset locally.
V|M4|Answering service|PT01 PT02 PT03|File|370|A voice is drawing men away from the posts.|Record a full qualifying call and follow the reply, or find the Operator’s last connection.|A valid call banks even if the Operator cannot arrive. Two completed calls can replace a missing reply.
`);
  family('A','Compare evidence','Which two rooms can explain the discrepancy?','Interaction',`
I|V1|Out of step|HC01 HC02|File|155|The civic clocks disagree with the control desk.|Record both time displays and tag the clock which drifted.|Either order. Compare the saved readings at any safehouse visit.
M|I1|Two batches|HB06 HB13|File|165|A sterile delivery has two different labels.|Compare the loading docket with one matching seal in Medical stores.|Close inspection works on empty crates. Loot remains available to everyone.
V|M2|Bad plate|PE01 PE05 PE08|File|225|Several vests carry new paint over old cracks.|Find a painted serial and match it to a failed inspection or fitting record.|The serial stays in your notebook until either cross-check is complete.
I|V3|Carbon copy|PF03 PF05 PF06|File|315|A test number is missing from the ledger.|Match two stencils to the impressions on the missing page at Test records.|Each stencil persists. A rubbing works if the original part has gone.
`);
  family('N','Route surveys','Which order leaves the shortest exposed leg?','Interaction',`
M|V1|Walking wounded|HB01 HB08 HB10|File|165|A stretcher route needs a clear turn at both ends.|Mark two passable doors between the ambulance desk and the ward or residents’ hall.|Any order. A blocked door can be replaced by another on the same frontage.
V|I1|Night service|HD03 HD18 HF10|File|190|The last bus can only take one approach to the concourse.|Check dispatch and one of two turning points. Mark the road with usable cover.|Save the first stop. Check a replacement from either side.
I|M3|Clear reception|PA09 PD09 PH10|File|255|The timber sheds hide the repeater from low ground.|Sample two of three roofline bearings from ground level, then record where their coverage overlaps.|A stronger and a weaker signal can bracket the overlap. No climbing exploit.
M|V4|Flood line|PG09 PB07 PX04|File|325|The outfall gauge is hard to read in the dark.|Take a water mark at two different heights and confirm the dry approach to East Sluice.|A closed exit still has a gauge. Leave by any assigned exit.
`);
  family('P','Switching power','Is the route you open worth the light and noise?','World',`
V|M1|Yard lights|@PF01 @PF02 PB01|World|185|A night watch cannot see both sides of the yard.|Trace a lighting feeder and restore either lamp circuit at its breaker.|An already powered lamp can be tested at the local switch. Main furnace stays cold.
I|V2|Separate feeds|@HF01 @HF02 @HF03|World|255|Two breakers are back-feeding the freight motor.|Read the upstream meter, then isolate either side and test the lift controls.|Use a test load when the lift is absent. A second raider gets an independent reading.
M|I2|Cold cabinet|HE09 HB13|World|250|Medical supplies need a cold stop near the market.|Take a regulator from Refrigeration service and start the cabinet, or use a carried cell and log the temporary feed.|The installed regulator stays credited. Avoid spending a second cell on an active cabinet.
V|I4|Battery reserve|PH05 PH07 PH01|World|345|Only one barracks feed can be kept on after dark.|Divert standby power to the radio or bunks. Confirm the live circuit at the destination.|A fresh check at the transfer board resumes the job if another player reroutes power.
`);
  family('W','Noisy work','Start the machine now or first give yourself a way out?','World',`
I|V1|Printer test|HC06 HC08|World|165|The dispatch labels no longer line up.|Start the stencil printer and take the strip it sends to dispatch.|An interrupted run leaves a jam to clear at either end. Reprint free.
M|I2|Steam cycle|HA02 HA15|World|230|The estate has no clean dressings.|Start a 20-second wash. Choose the quiet drain or open the street valve to finish early.|No capture circle. A completed load waits for collection until the raid ends.
V|M3|Proof load|PD03 PD04|World|310|The loading forks are rated for the wrong pallets.|Set a test weight and run the lift. Check the stop marks from the cab or the pit rail.|Abort with the kill switch and resume at the last safe lift height.
I|V4|Bleed valve|PB07 PB11|World|350|Pressure is building in a cold line.|Vent either side. Follow the visible plume to the gauge and record the fall.|The cold test can be repeated without relighting the furnace. A vented line has a manual test lever.
`);
  family('U','Resupply','Can the delivery be split, and where will the next runner need it?','Counters',`
M|V1|Waiting room|HB03 HB08|Donate|150|The ambulance run has lost its water stop.|Divide three bottles of water between the two lockers. Stock each at least once.|Deposit any amount. Show both locker totals before committing a unit.
V|I2|Dry packs|PD02 PD11|Donate|235|The line patrol is using two incompatible weapons.|Deliver one standard Shard pack and one Ribbon pack to separate lockers.|Only consume the requested energy. Keep loose remainders and bank each full pack.
I|M2|Scattered spares|HC08 HD16 HE20|Donate|240|No single crew can cover the whole line.|Leave a circuit in any two different service boxes.|The second box must differ. Do not charge for visiting the first twice.
M|I3|Burns trolley|PB05 PH04|Donate|285|A field trolley is missing a treatment kit.|Build a trauma kit or find one. Deliver it to either medical desk with two bandages.|The desk remembers partial deliveries. State exactly what remains.
`);
  family('C','Cross-district courier','What has to survive the first trip, and what can be replaced?','Ledger',`
V|M1|Shift copy|HD08 PD06|Relay|195|A freight shift was entered twice.|Extract the night docket, then post a carbon in the works time office.|The original stays filed. A replacement carbon costs nothing.
I|V2|Dark plate|PF03 HE13|Relay|260|Ion needs to know if a lens blank was already exposed.|Carry a sealed test plate to the city lab and collect the developed strip.|Once the bath is started the strip remains collectable. Print another if lost.
M|I3|Lot recall|HB05 PH04|Relay|285|The suspect batch also reached the works.|Read the lot in Pathology, then locate and quarantine the matching crate at the aid station.|The lot number travels in the notebook. Only the seal action needs a retry.
V|M4|Fault report|PE08 HB07 PE01|Relay|410|A harness keeps trapping the wearer’s arm.|Take the worn harness to the prosthetic workshop. Return its measurements to Armour inspection.|The workshop accepts the harness once. The return leg carries a replaceable drawing.
`);
  family('G','Freight','Travel light twice or gamble on the heavy route?','World',`
I|V2|Cable drum|HF04 HF08|World|240|Motor rewind is short of copper.|Move the drum with a trolley, or unwind it and deliver the two coils separately.|Each coil is a checkpoint. A rehearsal uses a short route with no special dose.
M|I2|Cold boxes|HB06 HB13|World|245|Cold deliveries are warming on the ramp.|Deliver the insulated box intact, or move two inner cans with a fresh ice pack each.|A delivered can stays counted. A second coolant pack is at either loading bay.
V|M3|Dead weight|PD03 PB02|World|335|Crane spares has a stranded drive unit.|Use the service cart, split the drive at the depot, or carry the whole assembly if you can.|Drop it without damage. Delivered halves stay in place. Strength can help but is optional.
I|V4|Backup cells|PH05 PH10|World|405|The hill relay needs its reserve restored.|Move three battery cases. Stage them at the shelter or expose yourself on the direct track.|Discharged cases recharge at either end. Each connected case banks separately.
`);
  family('X','Interception','Force contact, wait for a handoff or move on the aftermath?','World',`
M|I1|Ambulance bag|HB08 HB14|File|180|A medical bag disappeared at shift change.|Follow the courier, intercept the bag or read its tag when it reaches the canteen.|The tag goes on the wall at delivery. Nobody has to kill a human for it.
V|M2|Parcel run|PD07 PD05|World|260|Customs is receiving crates off the books.|Recover the transit seal in the yard, or break it at the receiving desk.|A dropped seal persists. The desk accepts its number if a rival took it.
I|V3|Cut transmission|PH07 PH09 PH10|File|320|A warden keeps changing the patrol channel.|Catch a live order on the radio or compare the duty cards against the hill log.|Bank one complete exchange. Two written halves substitute for an absent warden.
M|I4|Between fires|*|World|400|A relief crew needs a gap in a street fight.|Mark a safe crossing after two hostile groups engage. Approach from either side.|A recent fight leaves a second way to verify the crossing. Require no human player.
`);
  family('Y','Recovery','Press into a bad situation or come back with a better plan?','Ledger',`
V|M1|Lost ticket|HD14 HD01|World|175|A claim check points to the wrong depot.|Recover a numbered case from either desk and return it to the correct locker.|A new claim tag appears at both desks after a loss.
I|V2|Last reading|*|File|260|The final trace never reached the receiver.|Recover a recorder from your last failed route or from a missing survey crew.|Offer a crew recorder even to players with no deaths. Scan the serial once.
M|I3|Return bag|PG03 PH04|Extract|335|A rescue crew left its field kit behind.|Trace the kit from the desk and extract it. A sealed incident report is accepted if it was looted.|Another player taking the bag opens the report. No advantage for deliberate death.
V|I4|Unfinished shift|PD09 PD12|Relay|355|An interrupted repair is leaving a point unsecured.|Read the previous shift's repair state and finish its outstanding adjustment at the other end.|A death after the adjustment leaves only the signed inspection to collect.
`);
  family('E','Ways out','Is the shortcut worth signalling where you are?','World',`
I|M2|Return tone|HT01 HT02 HT03 @HF03|Extract|265|The exchange needs a recording from a live pickup.|Use the freight lift after the callback or record two complete telephone replies and leave by a normal pad.|Carry over the first reply. A failed lift never invalidates a normal exit.
M|V2|Clear the ramp|HX02 HB08|File|255|The ambulance route needs a last check before a pickup.|Survey the ramp and the nearest safe waiting position. Depart by any available route.|The ramp is an observation site even when it is not an assigned exit.
V|I3|Two ways home|*|Extract|345|Vale needs an alternative to the usual retreat.|Complete two successful runs from the same district using different named exits.|Track both districts independently. A repeated exit costs nothing and never resets the first.
I|M5|Last pulse|PX01 PX02 PX03 PX04|Extract|495|The pickup field is corrupting the final second of tape.|Record one complete portal opening from outside its ring. Take the tape through that portal or keep it for a quieter exit.|If it closes, the recording stays good for this raid. Any available pickup can complete the run.
`);
  window.Fieldwork={families,jobs};
})();
