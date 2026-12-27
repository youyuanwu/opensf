module boost.ut;

// Instantiate once without the delayed libc++ templates in the SF module interfaces.
template class boost::ut::reporter_junit<boost::ut::printer>;
