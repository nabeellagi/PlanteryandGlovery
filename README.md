<div align="center">

# **Plantery and Glovery!**

*Your desk best friend!*

*Deltarune inspired desk buddy*

</div>

---

# Sections!

- [What is Plantery and Glovery](#what-is-plantery-and-glovery)
  - [Why Do They Exist](#why-do-they-exist)
- [Wirings](#wirings)
- [3D Render (& Assembly Guide Visual)](#3d-render--assembly-guide-visual)
  - [Plantery](#plantery)
  - [Glovery](#glovery)
- [How to Make the Magnetic Pins Decoration](#how-to-make-the-magnetic-pins-decoration)
- [BOM](#bom)

---

# What is Plantery and Glovery

Introducing Plantery and Glovery!

Plantery is a smart pot that utilizes ESP32 and is connected to a capacitive moisture sensor, an LCD with a touchscreen, and an MP3 player module. Plantery is your annoying pot that wants you to take care of the plant inside it. Once the soil gets dry, Plantery would play its music. And in order to stop it, you'll need to restore the water content of the soil.

<img src="/Footages/1.png"/>
<img src="/Footages/2.png"/>
<img src="/Footages/5.png"/>

On the other hand, we have Glovery! Glovery is Plantery's companion, and then you might be asking about the connection between a glove and a pot!

<img src="/Footages/4.png"/>

<img src="/Footages/Enclosure/15.png"/>

Plantery isn't just as simple as a pot that plays audio when the soil is getting dry. Its interface is accompanied by an exercise alarm that is similar to a pomodoro timer. In the interval of 5-60 minutes per working session, Plantery would play its MP3 audio with the text shown on screen, "Exercise Time!"

So how do you stop this second alarm?

Wear Glovery! Glovery is packed with an MPU6050 module that detects your movement and sends its signal to Plantery. Once you finish an exercise session, the alarm will finally stop.

<img src="/Footages/planteryalarm.png"/>

Other than that, Plantery also looks for your emotional condition! Plantery's pot has Glovery's Box beside it. And you can decorate the box using the prebuilt magnetic pins inside this repo. Put the magnetic pins that show your current mood! Your co-worker or friends will be able to see it displayed on your desk.

<img src="/Footages/3.png"/>


## Why Do They Exist

If someone spends the entire day coding, animating, designing things, doing office tasks, and the list goes on that keeps you glued in your chair, you probably notice that you haven't moved at all. Plantery is there to remind you to move your body in between your focus sessions!

Additionally, Plantery also wants you to take care of the desk plant that you got on your desk. Even low-maintenance plants need water eventually, and because we aren't aware of the plant's condition and just think, "Oh yeah, it's just a desk plant," the plant could be wilting this entire time.

A phone reminder would be easier to swipe away. Additionally, the gamification feeling that is offered by both Plantery and Glovery makes it so that the owner would feel more motivated and consistent in taking care of both their own physical body and desk plant.

---

# Wirings

For details on wirings and all components needed feel free to check [here!](/Wiring/README.md)

<img src="Wiring/img/plantery.png">
<img src="Wiring/img/glovery.png">


---

# 3D Render (& Assembly Guide Visual)

## Plantery

Plantery has two enclosure that will be glued together in the end:
1. The Smart Pot
2. The Glove Box

Here's the full look of the Enclosure (front and back part)

<img src="/Footages/Enclosure/1.png"/>
<img src="/Footages/Enclosure/2.png"/>


In order to put the components inside, use the available pocket like slot and then add **VHB tape** or **Glue** since these components doesn't have a screw hole.

**ESP32 slot**

<img src="/Footages/Enclosure/3.png"/>

**DFMini Player**

<img src="/Footages/Enclosure/4.png"/>

**Except for TFT LCD, use M3x8 screws**

<img src="/Footages/Enclosure/14.png"/>

The empty circle slot for the smaller box besides the pot is used for magnetic decoration. So glue a M8x2 Neodymium magnet inside

<img src="/Footages/Enclosure/8.png"/>

**The full look inside**

<img src="/Footages/Enclosure/5.png"/>

----

## Glovery

Put the components inside this small Glovery Box Component

Here is the placement layout

<img src="/Footages/Enclosure/9.png"/>
<img src="/Footages/Enclosure/10.png"/>

For the MPU6050 module, use M3x5 screws.

<img src="/Footages/Enclosure/13.png"/>

Put this Enclosure at the top of the back part of the glove.

<img src="/Footages/Enclosure/15.png"/>

<img src="/Footages/Enclosure/16.png"/>

Image above is the size reference compared to a realistic hand model.

----

# How to Create the Magnetic Pins Decoration

1. Apply the stickers into any solid objects that you can shape. On this case I am using a left over strawboard. Cardboard would work too! Or custom 3d shaped base.
2. Glue a magnet onto its back
3. Make sure the directions its facing its correct so that it would stick to the Glove Box!

Here's what I did: 

<img src="/Footages/cutpin.gif"/>

----

# BOM

Feel free to check [here](BOM/main.csv)!