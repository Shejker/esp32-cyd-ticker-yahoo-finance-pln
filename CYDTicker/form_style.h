#pragma once
#include <Arduino.h>

static const char FORM_STYLE[] PROGMEM = R"CSS(<style>
:root{
  --ui-control-height:32px;
  --ui-page-gutter:14px;
  --ui-panel-padding:16px;
  --ui-panel-gap:16px;
  --ui-field-size:13px;
  --ui-action-size:12px;
  --ui-label-size:11px;
  --ui-help-size:11px;
}
html{-webkit-text-size-adjust:100%;text-size-adjust:100%}
.page-tabs{display:flex;align-items:center;gap:8px;margin-bottom:18px}
.page-tabs a{display:inline-flex;align-items:center;min-height:var(--ui-control-height);font-size:var(--ui-action-size);border:1px solid var(--border);border-radius:6px;padding:0 12px}
.page-tabs a[aria-current=page]{background:#0080ff;color:#fff;border-color:#0080ff}
:is(a,button,summary):focus-visible{outline:2px solid #0080ff;outline-offset:2px}
@media (max-width:600px){:root{--ui-control-height:36px;--ui-panel-padding:14px}}
@media (max-width:360px){:root{--ui-page-gutter:12px;--ui-panel-padding:12px}}
/* Mobile Safari zooms focused fields below 16px. Keep the touch layout compact. */
@media (hover:none) and (pointer:coarse){:root{--ui-field-size:16px}}
</style>)CSS";
