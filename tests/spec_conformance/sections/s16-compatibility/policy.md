# Section 16 has no executable case of its own

Section 16 is the compatibility and feature-gate policy. Its two factual tables
are pinned by cases elsewhere:

- the accepted C++-style spellings by `s11-classes-templates/pass/*`;
- the rejected ones by `s11-classes-templates/fail/cls_inheritance.cp`,
  `fail/cls_virtual.cp` and `fail/cls_template_specialisation.cp`.

CMP-3 is a process rule: a construct is either rejected, or recorded in section
17 with its tracking issue and an `unsupported/` case. Every such case in this
suite carries the issue number in its `.unsupported` record, which is what makes
the rule checkable in review.
