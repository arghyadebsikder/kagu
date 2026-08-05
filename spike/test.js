const createSpikeModule = require('./hello.js');

createSpikeModule().then(Module => {
  const cwrap = Module.cwrap;
  const echo = cwrap('spike_echo', 'string', ['string']);
  const free = cwrap('spike_free', null, ['number']); // free gets pointer, but wait we need to get pointer back to free it
  
  // Wait, if cwrap returns a string, it automatically copies the C string to JS string,
  // but it doesn't free the C string. 
  // Let's use ccall directly to manage memory if we need to free it,
  // or just ignore the leak for this quick test.
  // We'll just call it:
  console.log('Testing spike_echo...');
  const jsonResult = echo('Hello from Node!');
  console.log('Result:', jsonResult);
  
  if (jsonResult.includes('"ok":true')) {
    console.log('Test passed.');
  } else {
    console.error('Test failed.');
    process.exit(1);
  }
});
