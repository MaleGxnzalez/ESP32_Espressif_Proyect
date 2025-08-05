/**
 * Add gobals here
 */
var seconds 	= null;
var otaTimerVar =  null;
var wifiConnectInterval = null;

/**
 * Initialize functions here.
 */
$(document).ready(function(){
	//getUpdateStatus();
	startDHTSensorInterval();
	$("#connect_wifi").on("click", function(){
		checkCredentials();
	}); 

	$("#apply_rgb_range").on("click", function(){
        setRGB();
    });
	$("#apply_buzzer_intensity").on("click", function(){
        setBuzzerIntensity();
    });

	// Asigna la función saveBuzzerLimit al botón de guardar límite del buzzer
	$("#save_buzzer_limit").on("click", function(){
        saveBuzzerLimit();
    });
	$("#save_default_button").on("click", function(){
	    setRgbRange();
    });
	$("#defaultControl").on("click", function(){
        saveDefaultSettings();
    });
});   

/**
 * Gets file name and size for display on the web page.
 */        
function getFileInfo() 
{
    var x = document.getElementById("selected_file");
    var file = x.files[0];

    document.getElementById("file_info").innerHTML = "<h4>File: " + file.name + "<br>" + "Size: " + file.size + " bytes</h4>";
}

/**
 * Handles the firmware update.
 */
function updateFirmware() 
{
    // Form Data
    var formData = new FormData();
    var fileSelect = document.getElementById("selected_file");
    
    if (fileSelect.files && fileSelect.files.length == 1) 
	{
        var file = fileSelect.files[0];
        formData.set("file", file, file.name);
        document.getElementById("ota_update_status").innerHTML = "Uploading " + file.name + ", Firmware Update in Progress...";

        // Http Request
        var request = new XMLHttpRequest();

        request.upload.addEventListener("progress", updateProgress);
        request.open('POST', "/OTAupdate");
        request.responseType = "blob";
        request.send(formData);
    } 
	else 
	{
        window.alert('Select A File First')
    }
}

/**
 * Progress on transfers from the server to the client (downloads).
 */
function updateProgress(oEvent) 
{
    if (oEvent.lengthComputable) 
	{
        getUpdateStatus();
    } 
	else 
	{
        window.alert('total size is unknown')
    }
}

/**
 * Posts the firmware udpate status.
 */
function getUpdateStatus() 
{
    var xhr = new XMLHttpRequest();
    var requestURL = "/OTAstatus";
    xhr.open('POST', requestURL, false);
    xhr.send('ota_update_status');

    if (xhr.readyState == 4 && xhr.status == 200) 
	{		
        var response = JSON.parse(xhr.responseText);
						
	 	document.getElementById("latest_firmware").innerHTML = response.compile_date + " - " + response.compile_time

		// If flashing was complete it will return a 1, else -1
		// A return of 0 is just for information on the Latest Firmware request
        if (response.ota_update_status == 1) 
		{
    		// Set the countdown timer time
            seconds = 10;
            // Start the countdown timer
            otaRebootTimer();
        } 
        else if (response.ota_update_status == -1)
		{
            document.getElementById("ota_update_status").innerHTML = "!!! Upload Error !!!";
        }
    }
}

/**
 * Displays the reboot countdown.
 */
function otaRebootTimer() 
{	
    document.getElementById("ota_update_status").innerHTML = "OTA Firmware Update Complete. This page will close shortly, Rebooting in: " + seconds;

    if (--seconds == 0) 
	{
        clearTimeout(otaTimerVar);
        window.location.reload();
    } 
	else 
	{
        otaTimerVar = setTimeout(otaRebootTimer, 1000);
    }
}

/**
 * Gets DHT22 sensor temperature and humidity values for display on the web page.
 */


function getregValues()
{
	$.getJSON('/read_regs.json', function(data) {
		$("#reg_1").text(data["reg1"]);
		$("#reg_2").text(data["reg2"]);
		$("#reg_3").text(data["reg3"]);
		$("#reg_4").text(data["reg4"]);
		$("#reg_5").text(data["reg5"]);
		$("#reg_6").text(data["reg6"]);
		$("#reg_7").text(data["reg7"]);
		$("#reg_8").text(data["reg8"]);
		$("#reg_9").text(data["reg9"]);
		$("#reg_10").text(data["reg10"]);
	});
}

function getDHTSensorValues()
{
	$.getJSON('/dhtSensor.json', function(data) {
		$("#temperature_reading").text(data["temp"]);
	});
}

/**
 * Sets the interval for getting the updated DHT22 sensor values.
 */

function startDHTSensorInterval()
{
	setInterval(getDHTSensorValues, 5000);    
}


/**
 * Clears the connection status interval.
 */
function stopWifiConnectStatusInterval()
{
	if (wifiConnectInterval != null)
	{
		clearInterval(wifiConnectInterval);
		wifiConnectInterval = null;
	}
}

/**
 * Gets the WiFi connection status.
 */
function getWifiConnectStatus()
{
	var xhr = new XMLHttpRequest();
	var requestURL = "/wifiConnectStatus";
	xhr.open('POST', requestURL, false);
	xhr.send('wifi_connect_status');
	
	if (xhr.readyState == 4 && xhr.status == 200)
	{
		var response = JSON.parse(xhr.responseText);
		
		document.getElementById("wifi_connect_status").innerHTML = "Connecting...";
		
		if (response.wifi_connect_status == 2)
		{
			document.getElementById("wifi_connect_status").innerHTML = "<h4 class='rd'>Failed to Connect. Please check your AP credentials and compatibility</h4>";
			stopWifiConnectStatusInterval();
		}
		else if (response.wifi_connect_status == 3)
		{
			document.getElementById("wifi_connect_status").innerHTML = "<h4 class='gr'>Connection Success!</h4>";
			stopWifiConnectStatusInterval();
		}
	}
}

/**
 * Starts the interval for checking the connection status.
 */
function startWifiConnectStatusInterval()
{
	wifiConnectInterval = setInterval(getWifiConnectStatus, 2800);
}

/**
 * Connect WiFi function called using the SSID and password entered into the text fields.
 */
function connectWifi()
{
	// Get the SSID and password
	/*selectedSSID = $("#connect_ssid").val();
	pwd = $("#connect_pass").val();
	
	$.ajax({
		url: '/wifiConnect.json',
		dataType: 'json',
		method: 'POST',
		cache: false,
		headers: {'my-connect-ssid': selectedSSID, 'my-connect-pwd': pwd},
		data: {'timestamp': Date.now()}
	});
	*/
	selectedSSID = $("#connect_ssid").val();
	pwd = $("#connect_pass").val();
	
	// Create an object to hold the data to be sent in the request body
	var requestData = {
	  'selectedSSID': selectedSSID,
	  'pwd': pwd,
	  'timestamp': Date.now()
	};
	
	// Serialize the data object to JSON
	var requestDataJSON = JSON.stringify(requestData);
	
	$.ajax({
	  url: '/wifiConnect.json',
	  dataType: 'json',
	  method: 'POST',
	  cache: false,
	  data: requestDataJSON, // Send the JSON data in the request body
	  contentType: 'application/json', // Set the content type to JSON
	  success: function(response) {
		// Handle the success response from the server
		console.log(response);
	  },
	  error: function(xhr, status, error) {
		// Handle errors
		console.error(xhr.responseText);
	  }
	});


	//startWifiConnectStatusInterval();
}

/**
 * Checks credentials on connect_wifi button click.
 */
function checkCredentials()
{
	errorList = "";
	credsOk = true;
	
	selectedSSID = $("#connect_ssid").val();
	pwd = $("#connect_pass").val();
	
	if (selectedSSID == "")
	{
		errorList += "<h4 class='rd'>SSID cannot be empty!</h4>";
		credsOk = false;
	}
	if (pwd == "")
	{
		errorList += "<h4 class='rd'>Password cannot be empty!</h4>";
		credsOk = false;
	}
	
	if (credsOk == false)
	{
		$("#wifi_connect_credentials_errors").html(errorList);
	}
	else
	{
		$("#wifi_connect_credentials_errors").html("");
		connectWifi();    
	}
}

/**
 * Shows the WiFi password if the box is checked.
 */
function showPassword()
{
	var x = document.getElementById("connect_pass");
	if (x.type === "password")
	{
		x.type = "text";
	}
	else
	{
		x.type = "password";
	}
}


function setRgbRange() {
    // Obtener los valores de los text boxes
    const redMin = document.getElementById("red_min").value;
    const redMax = document.getElementById("red_max").value;
    const greenMin = document.getElementById("green_min").value;
    const greenMax = document.getElementById("green_max").value;
    const blueMin = document.getElementById("blue_min").value;
    const blueMax = document.getElementById("blue_max").value;

    // Crear un objeto con los datos
    const rgbRangeData = {
        min_red: parseInt(redMin),
        max_red: parseInt(redMax),
        min_green: parseInt(greenMin),
        max_green: parseInt(greenMax),
        min_blue: parseInt(blueMin),
        max_blue: parseInt(blueMax)
    };

    // Enviar los datos al servidor usando una solicitud POST
    $.ajax({
        url: '/setRGBRange.json', // El endpoint en tu servidor HTTP
        method: 'POST',
        contentType: 'application/json',
        data: JSON.stringify(rgbRangeData), // Convertir a JSON
        success: function(response) {
            console.log("Rangos RGB enviados con éxito:", response);
            alert("Rangos guardados correctamente");
        },
        error: function(xhr, status, error) {
            console.error("Error al enviar los rangos RGB:", error);
            alert("Error al guardar los rangos");
        }
    });
} 

/**
 * Función para ajustar la intensidad del buzzer mediante la barra de desplazamiento
 */
function setBuzzerIntensity() {
    // Obtener el valor de la barra deslizante para la intensidad del buzzer
    let intensity = document.getElementById("buzzer_intensity_range").value;

    // Crear un objeto con los datos de la intensidad
    let buzzerData = {
        intensity: parseInt(intensity)
    };

    // Enviar los datos al servidor usando una solicitud POST
    $.ajax({
        url: '/setBuzzerIntensity.json', // El endpoint en tu servidor HTTP
        method: 'POST',
        contentType: 'application/json',
        data: JSON.stringify(buzzerData), // Convertir a JSON
        success: function(response) {
            console.log("Intensidad del buzzer enviada con éxito:", response);
            alert("Intensidad del buzzer ajustada correctamente");
        },
        error: function(xhr, status, error) {
            console.error("Error al enviar la intensidad del buzzer:", error);
            alert("Error al ajustar la intensidad del buzzer");
        }
    });
}

/**
 * Función para guardar el límite de temperatura del buzzer
 */
function saveBuzzerLimit() {
    // Obtener el valor del text box para el límite de temperatura
    let limit = document.getElementById("buzzer_limit").value;

    // Crear un objeto con los datos del límite
    let limitData = {
        limit: parseFloat(limit)  // Cambié 'threshold' por 'limit'
    };

    // Enviar los datos al servidor usando una solicitud POST
    $.ajax({
        url: '/saveBuzzerLimit.json', // El endpoint en tu servidor HTTP
        method: 'POST',
        contentType: 'application/json',
        data: JSON.stringify(limitData), // Convertir a JSON
        success: function(response) {
            console.log("Límite del buzzer enviado con éxito:", response);
            alert("Límite de temperatura del buzzer guardado correctamente");
        },
        error: function(xhr, status, error) {
            console.error("Error al enviar el límite del buzzer:", error);
            alert("Error al guardar el límite de temperatura del buzzer");
        }
    });
}


/**
 * Función para guardar las configuraciones como predeterminadas en la memoria flash
 */
/* function saveDefaultSettings() {
    // Obtener los valores actuales del rango RGB
    const redMin = document.getElementById("red_min").value;
    const redMax = document.getElementById("red_max").value;
    const greenMin = document.getElementById("green_min").value;
    const greenMax = document.getElementById("green_max").value;
    const blueMin = document.getElementById("blue_min").value;
    const blueMax = document.getElementById("blue_max").value;

    // Obtener el valor de la intensidad del buzzer
    const buzzerIntensity = document.getElementById("buzzer_intensity_range").value;

    // Obtener el valor del límite de activación del buzzer
    const buzzerLimit = document.getElementById("buzzer_threshold").value;

    // Crear un objeto con los datos actuales
    const defaultSettings = {
        min_red: parseInt(redMin),
        max_red: parseInt(redMax),
        min_green: parseInt(greenMin),
        max_green: parseInt(greenMax),
        min_blue: parseInt(blueMin),
        max_blue: parseInt(blueMax),
        buzzer_intensity: parseInt(buzzerIntensity),
        buzzer_limit: parseFloat(buzzerLimit)
    };

    // Enviar los datos al servidor usando una solicitud POST
    $.ajax({
        url: '/saveDefaultSettings.json', // El endpoint en tu servidor HTTP
        method: 'POST',
        contentType: 'application/json',
        data: JSON.stringify(defaultSettings), // Convertir a JSON
        success: function(response) {
            console.log("Configuraciones guardadas como predeterminadas:", response);
            alert("Configuraciones guardadas como predeterminadas");
        },
        error: function(xhr, status, error) {
            console.error("Error al guardar las configuraciones predeterminadas:", error);
            alert("Error al guardar las configuraciones predeterminadas");
        }
    });
}
 */

function saveDefault() {
    // Obtener los valores actuales del rango RGB
    const redMin = document.getElementById("red_min").value;
    const redMax = document.getElementById("red_max").value;
    const greenMin = document.getElementById("green_min").value;
    const greenMax = document.getElementById("green_max").value;
    const blueMin = document.getElementById("blue_min").value;
    const blueMax = document.getElementById("blue_max").value;

    // Obtener el valor del límite de activación del buzzer
    const buzzerLimit = document.getElementById("buzzer_limit").value;

    // Crear un objeto con los datos actuales
    const defaultSettings = {
        red_min: parseInt(redMin),
        red_max: parseInt(redMax),
        green_min: parseInt(greenMin),
        green_max: parseInt(greenMax),
        blue_min: parseInt(blueMin),
        blue_max: parseInt(blueMax),
        buzzer_limit: parseFloat(buzzerLimit)
    };

    // Mostrar el JSON en la consola para verificarlo antes de enviarlo
    console.log("Datos JSON que se enviarán:", defaultSettings);

    // Enviar los datos al servidor usando una solicitud POST
    $.ajax({
        url: '/saveDefaultSettings',
        method: 'POST',
        contentType: 'application/json',
        data: JSON.stringify(defaultSettings), // Convertir a JSON
        success: function(response) {
            console.log("Configuraciones guardadas como predeterminadas:", response);
            alert("Configuraciones guardadas como predeterminadas");
        },
        error: function(xhr, status, error) {
            console.error("Error al guardar las configuraciones predeterminadas:", error);
            alert("Error al guardar las configuraciones predeterminadas");
        }
    });
}



function send_register()
{
    // Assuming you have selectedNumber, hours, minutes variables populated from your form
    selectedNumber = $("#selectNumber").val();
    hours = $("#hours").val();
    minutes = $("#minutes").val();
    
    // Create an array for selected days
    var selectedDays = [];
    if ($("#day_mon").prop("checked")) selectedDays.push("1");
	else selectedDays.push("0");
    if ($("#day_tue").prop("checked")) selectedDays.push("1");
	else selectedDays.push("0");
    if ($("#day_wed").prop("checked")) selectedDays.push("1");
	else selectedDays.push("0");
    if ($("#day_thu").prop("checked")) selectedDays.push("1");
	else selectedDays.push("0");
    if ($("#day_fri").prop("checked")) selectedDays.push("1");
	else selectedDays.push("0");
    if ($("#day_sat").prop("checked")) selectedDays.push("1");
	else selectedDays.push("0");
    if ($("#day_sun").prop("checked")) selectedDays.push("1");
	else selectedDays.push("0");

    // Create an object to hold the data to be sent in the request body
    var requestData = {
        'selectedNumber': selectedNumber,
        'hours': hours,
        'minutes': minutes,
        'selectedDays': selectedDays,
        'timestamp': Date.now()
    };

    // Serialize the data object to JSON
    var requestDataJSON = JSON.stringify(requestData);

	$.ajax({
		url: '/regchange.json',
		dataType: 'json',
		method: 'POST',
		cache: false,
		data: requestDataJSON, // Send the JSON data in the request body
		contentType: 'application/json', // Set the content type to JSON
		success: function(response) {
		  // Handle the success response from the server
		  console.log(response);
		},
		error: function(xhr, status, error) {
		  // Handle errors
		  console.error(xhr.responseText);
		}
	  });

    // Print the resulting JSON to the console (for testing)
    //console.log(requestDataJSON);
}

/**
 * toogle led function.
 */
function read_reg()
{

	
	$.ajax({
		url: '/readreg.json',
		dataType: 'json',
		method: 'POST',
		cache: false,
		//headers: {'my-connect-ssid': selectedSSID, 'my-connect-pwd': pwd},
		//data: {'timestamp': Date.now()}
	});
//	var xhr = new XMLHttpRequest();
//	xhr.open("POST", "/toogle_led.json");
//	xhr.setRequestHeader("Content-Type", "application/json");
//	xhr.send(JSON.stringify({data: "mi información"}));
}


function erase_register()
{
    // Assuming you have selectedNumber, hours, minutes variables populated from your form
    selectedNumber = $("#selectNumber").val();



    // Create an object to hold the data to be sent in the request body
    var requestData = {
        'selectedNumber': selectedNumber,
        'timestamp': Date.now()
    };

    // Serialize the data object to JSON
    var requestDataJSON = JSON.stringify(requestData);

	$.ajax({
		url: '/regchange.json',
		dataType: 'json',
		method: 'POST',
		cache: false,
		data: requestDataJSON, // Send the JSON data in the request body
		contentType: 'application/json', // Set the content type to JSON
		success: function(response) {
		  // Handle the success response from the server
		  console.log(response);
		},
		error: function(xhr, status, error) {
		  // Handle errors
		  console.error(xhr.responseText);
		}
	  });

    // Print the resulting JSON to the console (for testing)
    //console.log(requestDataJSON);
}


// Función para alternar el estado del LED
function toggleLed() {
    $.ajax({
        url: '/toogle_led.json', // Endpoint en el ESP32
        method: 'POST',
        success: function(response) {
            // Cambia el color y texto del botón según el estado actual del LED
            let button = $("#toggle_led_btn");
            if (button.hasClass("led-off")) {
                button.removeClass("led-off").addClass("led-on");
                button.text("Apagar LED");
            } else {
                button.removeClass("led-on").addClass("led-off");
                button.text("Prender LED");
            }
        },
        error: function(xhr, status, error) {
            console.error("Error toggling LED:", xhr.responseText);
        }
    });
}


// Asigna la función toggleLed al botón
$(document).ready(function() {
    $("#toggle_led_btn").on("click", function() {
        toggleLed();
    });
});

/* // Función para enviar los límites de temperatura al servidor
function setFanPwm() {
    // Obtener los valores de los text boxes para el límite mínimo y máximo de temperatura
    let tempMin = document.getElementById("fan_temp_min").value;
    let tempMax = document.getElementById("fan_temp_max").value;

    // Crear un objeto con los datos de los límites
    let fanPwmData = {
        min_temp: parseFloat(tempMin),
        max_temp: parseFloat(tempMax)
    };

    // Enviar los datos al servidor usando una solicitud POST
    $.ajax({
        url: '/setFanPwmLimits.json', // El endpoint en tu servidor HTTP
        method: 'POST',
        contentType: 'application/json',
        data: JSON.stringify(fanPwmData), // Convertir a JSON
        success: function(response) {
            console.log("Límites de temperatura enviados con éxito:", response);
            alert("Límites de temperatura aplicados correctamente");
        },
        error: function(xhr, status, error) {
            console.error("Error al enviar los límites de temperatura:", error);
            alert("Error al aplicar los límites de temperatura");
        }
    });
} */

// Función para actualizar dinámicamente el valor del PWM en la página
function updateFanPwmDisplay() {
    // Realiza una solicitud GET al servidor para obtener el valor actual de PWM del ventilador
    $.getJSON('/getFanPwmValue.json', function(data) {
        // Actualiza el contenido del elemento HTML con el valor de PWM recibido
        $("#fan_pwm_value").text(data["pwm"] + "%");
    });
}

// Llamar a la función updateFanPwmDisplay periódicamente para actualizar el valor del PWM en la página
setInterval(updateFanPwmDisplay, 1000); // Actualiza el valor de PWM cada 1 segundo

function setRGB() {
    let red = document.getElementById("red_range").value;
    let green = document.getElementById("green_range").value;
    let blue = document.getElementById("blue_range").value;

    let data = {
        red: parseInt(red),
        green: parseInt(green),
        blue: parseInt(blue)
    };

    // Enviar solicitud POST al ESP32
    $.ajax({
        url: '/set_rgb',
        method: 'POST',
        contentType: 'application/json',
        data: JSON.stringify(data),
        success: function(response) {
            console.log("Color RGB cambiado:", response);
        },
        error: function(xhr, status, error) {
            console.error("Error al cambiar color RGB:", error);
        }
    });
}




function brigthness_up() 
{	
	$.ajax({
		url: '/toogle_led.json',
		dataType: 'json',
		method: 'POST',
		cache: false,
	});

}


// Función para enviar los límites de temperatura al servidor
function setFanPwm() {
    // Obtener los valores de los text boxes para el límite mínimo y máximo de temperatura
    let tempMin = document.getElementById("fan_temp_min").value;
    let tempMax = document.getElementById("fan_temp_max").value;

    // Crear un objeto con los datos de los límites
    let fanPwmData = {
        min_temp: parseFloat(tempMin),
        max_temp: parseFloat(tempMax)
    };

    // Enviar los datos al servidor usando una solicitud POST
    $.ajax({
        url: '/setFanPwmLimits.json', // El endpoint en tu servidor HTTP
        method: 'POST',
        contentType: 'application/json',
        data: JSON.stringify(fanPwmData), // Convertir a JSON
        success: function(response) {
            console.log("Límites de temperatura enviados con éxito:", response);
            alert("Límites de temperatura aplicados correctamente");
            document.getElementById("fan_temp_min").value = '';  // Limpia el text box después de enviar
            document.getElementById("fan_temp_max").value = '';  // Limpia el text box después de enviar
       
        },
        error: function(xhr, status, error) {
            console.error("Error al enviar los límites de temperatura:", error);
            alert("Error al aplicar los límites de temperatura");
        }
    });

 }
    



// Función para actualizar dinámicamente el valor del PWM en la página
function updateFanPwmDisplay() {
    // Realiza una solicitud GET al servidor para obtener el valor actual de PWM del ventilador
    $.getJSON('/getFanPwmValue.json', function(data) {
        // Actualiza el contenido del elemento HTML con el valor de PWM recibido
        $("#fan_pwm_value").text(data["pwm"] + "%");
    });
}










    










    


