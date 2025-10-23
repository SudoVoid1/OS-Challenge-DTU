
HYPOTHESIS: By caching the solutions to requests (hash, start, and end values) sent by the client, we can increase the efficiency of the server when those requests are sent again.

The most simple way to implement caching here is a hashtable. Although the underlying implementation again requires more testing to see if open-addressing or bucketing/chaining would be better.




