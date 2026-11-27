App.Log("Hello from ScriptHost!");

var sum = App.Sum(10, 20);

App.Log("Sum: " + sum);

var value = App.GetValue();

App.Log("Value: " + value);

App.SaveResult(sum);