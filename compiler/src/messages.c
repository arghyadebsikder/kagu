#include "messages.h"

const char *MSG_ERR_UNDECLARED = "Line %d: \"%s\" declare kora hoy nai.";
const char *MSG_SUGGEST_KEYWORD = "Tumi ki \"%s\" bolte cheyecho?";
const char *MSG_ERR_REDECLARED = "Line %d: \"%s\" agei declare kora hoyeche (line %d).";
const char *MSG_ERR_ASSIGN_STR_TO_NUM = "Line %d: \"shongkha\"-te \"lekha\" rakha jabe na.";
const char *MSG_ERR_ASSIGN_NUM_TO_STR = "Line %d: \"lekha\"-te \"shongkha\" rakha jabe na.";
const char *MSG_ERR_TYPE_MIX_STR = "Line %d: \"lekha\" er shathe onno data meshano jabe na.";
const char *MSG_ERR_COMPARE_STR = "Line %d: \"lekha\" diye shudhu \"==\" ba \"!=\" check kora jabe.";
const char *MSG_WARN_COND_JODI = "Line %d: \"jodi()\" er bhitore tulona (comparison) lagbe.";
const char *MSG_WARN_COND_JOTOKKHON = "Line %d: \"jotokkhon()\" er bhitore tulona (comparison) lagbe.";
const char *MSG_WARN_COND_CHALAO = "Line %d: \"chalao()\" er bhitore tulona (comparison) lagbe.";

const char *MSG_ERR_ARG_COUNT = "Line %d: \"%s\" e %d ta argument lage, tumi %d ta diyecho.";
const char *MSG_ERR_ARG_TYPE = "Line %d: \"%s\" er %d number argument e \"%s\" lagbe.";
const char *MSG_ERR_UNDEF_FUNC = "Line %d: \"%s\" naame kono kaj nai.";
const char *MSG_ERR_MISSING_RETURN = "Line %d: \"%s\" theke kichu ferot dewa hoy nai.";
const char *MSG_ERR_TOP_LEVEL_RETURN = "Line %d: \"ferot\" shudhu kaj (function) er bhitore dewa jabe.";
const char *MSG_ERR_EMPTY_RETURN = "Line %d: \"ferot\" er sathe kono man (value) dewa hoy nai.";
const char *MSG_ERR_BREAK_OUTSIDE_LOOP = "Line %d: \"thamo\" shudhu loop er bhitore kaj kore.";

const char *MSG_ERR_DIV_ZERO = "Line %d: shunno diye bhag kora jabe na.";
const char *MSG_ERR_LOOP_LIMIT = "Line %d: loop 1,000,000 barer beshi ghureche.";
const char *MSG_ERR_CALL_DEPTH = "Line %d: kaj (function) onak beshi bar call hoyeche.";

/* T-062: nao() tried to read but the supplied input string was exhausted */
const char *MSG_ERR_INPUT_EXHAUSTED = "Line %d: input ses hoye geche.";
