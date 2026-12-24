struct Widget { int id; };
struct Res { ~Res() {} int id; };
struct Bad { int id; };
// ANNOTATE Widget serializable cplus_class
// ANNOTATE Res ffi_export cplus_resource
// ANNOTATE Bad cplus_resource
