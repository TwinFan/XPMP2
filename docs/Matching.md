Model Matching
==

"Model Matching" describes how XPMP2 picks one of the installed CSL models
to _match_ with what your plugins would like to draw into the simulator's
sky. Users will have installed a varying amount of CSL models from which
XPMP2 can choose.

Matching takes place
- upon creation of a new plane, preferably by instantiating a new object
  of your aircraft class derived from [`XPMP2::Aircraft`](html/classXPMP2_1_1Aircraft.html),
- when specifically instructed, e.g. by calling `XPMP2::Aircraft::ChangeModel`
  or `XPMP2::Aircraft::ReMatchModel`.

Input
--

Matching is based on 4 input parameters:
- The ICAO **aircraft type designator** of the plane,
- the ICAO **operator code** to identify the airline,
- a **Call Sign** as a fallback to identify the airline,
- a text to identify a **special livery**.

All parameters are optional. Pass an empty string if you can't provide details.

Internally, 3 more parameters matter:
- A parameter named **related group**,
  derived from the ICAO aircraft type designator:
  There are many similar looking aircraft models in the world...just think of
  A319, A320, A321. The `related.txt` files combines all similar looking models
  into one line, which make up such a group. Each aircraft type is allowed to
  appear at maximum once in the entire file.
  The idea is to use a A320 model if a necessary A319 model is not available.
- A parameter named **related operator group**,
  derived from the ICAO airline code:
  There are airlines identified by differing airline codes (and call signs),
  which still share the same liveries or even actual planes,
  like subsidaries of mother airlines. The idea is that EUK (Aer Lingus UK)
  can use the same liveries as EIN (Air Lingus Ireland) if
  no EUK-specific livery is available.
- The **default livery** as _optionally_ configured with `XPMPSetDefaultLivery(...)`
  is attempted to be matched if there is no more specific livery available.
  This even allows to
  [configure white liveries](https://twinfan.gitbook.io/livetraffic/setup/installation/step-by-step#white-csl-liveries)
  instead of falling back to XPMP2's random pick.

Aircraft / airline / livery combinations available for the user are listed in the
`xsb_aircraft.txt` files in the user's CSL model folders.
[See here](XSBAircraftFormat.html) for the format of that file and
how it defines the Aircraft / airline / livery information.
The Aircraft type determines a lot of technical aspects like
"has rotor" or Wake Turbulence Category etc., which are looked
up from files like `Doc8643.txt`. 
XPMP2 reads all of the CSL model information and other reference inforomation
into a cache when your plugin calls `XPMPLoadCSLPackage`, i.e. typically at startup.

Procedure
--

Model Matching performs 14 comparisons between the parameters you pass
during aircraft creation and the available models. They are rated
according to the following priority from broad to fine-grained attributes:

1. **"has rotor"** - this avoids picking a winged model for a helicopter
2. **ICAO aircraft class type** - landplane, seaplane, helicopter, ...
3. **Wake Turbulence Category** - a good rough general size indicator
4. **Number of engines**
5. **Engine type** - jet, turbo, piston
6. **Related group** - see above, groups similar-looking models like A319, A320, A321
7. **[ICAO airline](https://en.wikipedia.org/wiki/List_of_airline_codes) / operator _and_ related group** together match
   (this means that a "related" model with matching livery is preferred over an
   exactly matching aircraft with wrong livery)
8. **Related operator group _and_ related group** together match
   (this means that a "related" model with a matching group livery is preferred over an
   exactly matching aircraft with wrong livery)
9. **Default livery _and_ related group** together match
10. **[ICAO aircraft type designator](https://www.icao.int/publications/DOC8643/Pages/Search.aspx)** - like A320, A388, B738, B741, C172, MD82, ..
11. **Related operator group** - see above, groups similar-looking airlines like EIN for EUK
12. **ICAO airline / operator** - like AAL, AFR, BAW, DLH, SWA, WJA, ... -OR- does the **Call Sign** *begin with* the `<operator>` code as per xsb\_aircraft.txt `MATCHES` definition
13. **Default livery**
14. **Special Livery**, typically specific to a single airframe (for example, LiveTraffic passes in the registration number as match criterion)

The better a potential CSL model matches with the passed-in parameters
the more of the above attributes match, the higher is the "match quality".
Higher priority attributes count more than lower ones: technically it is a bit mask
with the number 1 attribute at the most significant bit.

The model with the best match quality is picked. If there are several models
ending up with the same match quality, then XPMP2 takes a random pick
from the set of equally rated models.
This often happens if there are several models available for the expected
ICAO aircraft type designator, but none of them has the correct livery
for the requested operator.
Configuring a default livery can override the random behaviour in this case.

Implementation is in `CSLFindMatch(...)` in `src/CSLModels.cpp`.

Logging
--

If you are interested in how models are picked then you can activate
logging of model matching: In your configuration callback return
`1` for key `XPMP_CFG_ITM_MODELMATCHING` and
`0` or `1` for key `XPMP_CFG_ITM_LOGLEVEL`.

With model matching logging activated, XPMP2 writes info into `Log.txt` like this:

```
...CSLFindMatch: MATCH INPUT: Type=B739 (WTC=M,Class=L2J,Related=56), Airline=UAL (relOp=0) / Call Sign=UAL1274, Livery=N30401
...CSLModels.cpp:1361/CSLFindMatch: MATCH FOUND: Type=B739 (WTC=M,Class=L2J,Related=56), Airline=UAL (relOp=0), Livery= / Quality = 38 -> BB_Boeing B739_UAL

...CSLModels.cpp:1249/CSLFindMatch: MATCH INPUT: Type=E75L (WTC=M,Class=L2J,Related=89), Airline=ASH (relOp=0) / Call Sign=ASH6114, Livery=N89342
...CSLModels.cpp:1361/CSLFindMatch: MATCH FOUND: Type=E190 (WTC=M,Class=L2J,Related=89), Airline=LZB (relOp=0), Livery= / Quality = 64 -> BB_Jets E190_LZB

...CSLModels.cpp:1249/CSLFindMatch: MATCH INPUT: Type=B737 (WTC=M,Class=L2J,Related=56), Airline=SWA (relOp=16) / Call Sign=SWA4322, Livery=N907WN
...CSLModels.cpp:1361/CSLFindMatch: MATCH FOUND: Type=B737 (WTC=M,Class=L2J,Related=56), Airline=SWA (relOp=16), Livery= / Quality = 2 -> BB_Boeing B737_SWA
```

Note that "quality" is reported inverse here in `Log.txt` (as it is used in
XPMP2's code): Lower numbers are better matches.

For example: The second match (Quality = 64) is a comparably bad one as the plane isn't
the exact type (E190 instead of E75L) and the livery doesn't match at all with
Operator/Call Sign "ASH".

The last one is a near-perfect match (Quality = 2) with exact type B737 and exact operator SWA.
(There is just one way to make it even better: With airframe-specific livery based on
registration.)
