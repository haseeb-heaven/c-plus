# Section 18 has no executable case of its own

Section 18 lists the places where the implementation and this document
disagreed. Each row that is observable is already recorded by the case named in
its "Recorded in" column:

- row 1 (`nullptr` exempt from the null-constant check) —
  `s08-nullability/pass/nul_nullptr_is_null.cp` and
  `s08-nullability/fail/nul_null_assign.cp`, which differ only in the spelling of
  the null constant.

Rows 2–5 are diagnostic-quality issues with no program-meaning change; they are
recorded in prose with their evidence.  The three former divergences that were
defects (#339 braced defer, #336 field initializers with a constructor, #337
catch parameter type) are fixed on `develop` and now have passing or must-fail
cases instead of `unsupported/` records — §18.1 lists them.
