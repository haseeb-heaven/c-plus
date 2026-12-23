# Section 17 has no executable case of its own

Section 17 is a list of constructs and properties C+ 0.3.3 does not provide.
Each entry that is a piece of syntax is recorded, with its current behaviour, as
an `unsupported/` case in the section that owns the syntax:

| NIM entry | Recorded by |
| --- | --- |
| NIM-6 (no borrow operator) | `s06-ownership/unsupported/own_borrow_operator.cp` |
| NIM-7 (single-statement defer) | `s05-control-flow/unsupported/ctl_defer_block.cp` |
| NIM-8 (second explicit destruction) | `s04-resources/unsupported/res_second_explicit_drop.cp` |
| NIM-9 (field initializers with a ctor) | `s11-classes-templates/unsupported/cls_field_init_with_ctor.cp` |
| NIM-10 (catch parameter type) | `s07-exceptions/unsupported/exc_wrong_handler_type.cp` |
| NIM-5 (no trust annotation) | `s13-ffi-boundary/unsupported/ffi_trusted_attribute.cp` |

The remaining entries (no borrow checker, no temporal safety outside tracked
owners, no cross-TU ownership, no WASM safety claim, unchecked general
arithmetic, no race verification) describe an absence of analysis rather than a
construct, so a passing program cannot demonstrate them. They are stated as
prose and are not claimed as guarantees anywhere in the document.
