namespace LaboService.Exceptions;

public class DateLimiteDepasseeException(string motif) : LaboException(motif);
