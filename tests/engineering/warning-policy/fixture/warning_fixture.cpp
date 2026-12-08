[[deprecated("wfc_deprecated_probe")]] int obsolete_function() {
    return 1;
}

int fixture() {
#ifdef WFC_TEST_DEPRECATION
    return obsolete_function();
#else
    return 0;
#endif
}
