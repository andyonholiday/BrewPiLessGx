# Glossary

**Quiet hours**: the daily time window in which the controller keeps the compressor, heater and fan off. Set by a start and an end time of day; the window may cross midnight.

**Pre-cool**: the 30 minutes before quiet hours start, in which the fridge target is 1 degree lower so the fridge enters quiet hours cold.

**Phase**: what quiet hours asks of the controller at this moment. One of *normal* (control as usual), *pre-cool*, or *hold* (keep everything off). The phase follows the clock and the compressor: a compressor never starts in the last minutes before quiet hours, and a running compressor finishes its minimum cooling time before a hold begins.
