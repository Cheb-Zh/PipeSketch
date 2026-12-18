def superscript(n):
    """
        Get the superscript value used for labels in plots
    """
    sup_map = str.maketrans("0123456789-", "⁰¹²³⁴⁵⁶⁷⁸⁹⁻")
    return str(n).translate(sup_map)