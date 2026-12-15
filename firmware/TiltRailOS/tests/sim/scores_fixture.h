// Made by the relay itself (relay/src/index.js in the repo TiltRail-scores: serialize()), so the
// simulator reads exactly the layout the relay writes. @MINE@ and @OTHER@ stand for the rails
// (g2 or bench); the scenario fills them in. To make it again: see the comment in scenarios5.h.
static const char* const SCORES_FIXTURE = R"FIX({
"v":1,
"updated":"2026-12-11T10:05:00Z",
"banned":[],
"stats":{"day":"2026-12-11","new":3},
"boards":{
"chase.@MINE@":[
{"tag":"BOB","score":1840,"dev":"aaaaaaaaaaa1","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
{"tag":"KIM","score":1500,"dev":"aaaaaaaaaaa2","hw":"E2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
{"tag":"ZED","score":1210,"dev":"aaaaaaaaaaa3","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
{"tag":"MAX","score":900,"dev":"aaaaaaaaaaa4","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
{"tag":"EVE","score":640,"dev":"aaaaaaaaaaa5","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
{"tag":"AJH","score":320,"dev":"5150abcdef01","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"}
],
"chase.@OTHER@":[
{"tag":"XXX","score":9999,"dev":"bbbbbbbbbbb1","hw":"BENCH","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"}
],
"recall.@MINE@":[
{"tag":"AJH","score":14,"dev":"5150abcdef01","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
{"tag":"BOB","score":11,"dev":"aaaaaaaaaaa1","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"}
],
"along3.@MINE@":[
{"tag":"KIM","score":251,"dev":"aaaaaaaaaaa2","hw":"E2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"}
]
}
}
)FIX";
