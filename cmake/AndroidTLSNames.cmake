# Keep the upstream symbol versions while changing the two Android SONAMEs.
file(READ Configurations/15-android.conf android)
if(NOT android MATCHES "shlib_variant")
    string(REPLACE "shared_extension => \".so\"," "shared_extension => \".so\",\n        shlib_variant => \"_3\"," android "${android}")
    file(WRITE Configurations/15-android.conf "${android}")
endif()
file(READ util/mkdef.pl exports)
string(REPLACE "OPENSSL\${SO_VARIANT}_" "OPENSSL_" exports "${exports}")
file(WRITE util/mkdef.pl "${exports}")
