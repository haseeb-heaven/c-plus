# Section 18 has no executable case of its own

Section 18 lists the places where the implementation and this document
disagreed. Each row that is observable is already recorded by the case named in
its "Recorded in" column:

- row 1 (braced defer block) — `s05-control-flow/unsupported/ctl_defer_block.cp`
- row 2 (field initializer with a ctor) — `s11-classes-templates/unsupported/cls_field_init_with_ctor.cp`
- row 3 (catch parameter type) — `s07-exceptions/unsupported/exc_wrong_handler_type.cp`
- row 4 (`nullptr` exempt from the null-constant check) —
  `s08-nullability/pass/nul_nullptr_is_null.cp` and
  `s08-nullability/fail/nul_null_assign.cp`, which differ only in the spelling of
  the null constant.

Rows 5–8 are diagnostic-quality issues with no program-meaning change; they are
recorded in prose with their evidence.
