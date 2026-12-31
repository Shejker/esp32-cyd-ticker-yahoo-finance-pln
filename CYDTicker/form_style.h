#pragma once
#include <Arduino.h>

static const char FORM_STYLE[] PROGMEM = R"CSS(<style>
:root{
  --ui-control-height:32px;
  --ui-field-size:13px;
  --ui-action-size:12px;
  --ui-label-size:11px;
  --ui-help-size:11px;
}
html{-webkit-text-size-adjust:100%;text-size-adjust:100%}
@media (max-width:600px){:root{--ui-control-height:36px}}
/* Mobile Safari zooms focused fields below 16px. Keep the touch layout compact. */
@media (hover:none) and (pointer:coarse){:root{--ui-field-size:16px}}
</style>)CSS";
