package com.bore2.game;

import com.bore2.game.FamilyDraft.Page;

/** Exercise the wizard state without any Android dependencies or a real save. */
public final class FamilyDraftTest {
    private static int checks;
    private static void check(boolean value,String message){
        if(!value)throw new AssertionError(message);
        checks++;
    }
    public static void main(String[] args){
        FamilyDraft solo=new FamilyDraft(false);
        check(!solo.changed()&&!solo.start()&&!solo.back(),"initial draft is inert");
        check(solo.next()&&solo.page()==Page.DOG&&!solo.start(),"pet choice required");
        check(solo.dog()==null&&solo.next()&&solo.ready(),"solo by default");
        check(!solo.next()&&solo.start()&&solo.name().equals("Bore"),"only Start commits solo");
        check(!solo.start()&&!solo.back()&&!solo.next(),"one start per wizard");
        FamilyDraft d=new FamilyDraft(true);
        d.typeName("\u200b  ");
        check(!d.next()&&d.page()==Page.BORE,"no blank names");
        d.typeName("  Nia    🌊  ");
        for(int field=0;field<AvatarStyle.FIELDS.length;field++){
            int last=AvatarStyle.options(field).length-1;
            d.dress(field,last);
            check(d.style().choice(field)==last,"appearance field "+field);
        }
        int style=d.style().encode();
        check(d.changed()&&d.next()&&d.name().equals("Nia 🌊"),"canonical player");
        d.includeDog(true);
        d.customize(5,4,3,2);
        d.typeName(" ");
        check(!d.next()&&d.page()==Page.DOG,"blank dog name blocked");
        d.includeDog(false);
        check(d.dog()==null&&d.next()&&d.page()==Page.REVIEW,"hidden blank dog does not block solo");
        check(!d.ready()&&!d.start(),"existing world requires confirmation");
        check(d.back()&&d.page()==Page.DOG,"back to pet choice");
        d.includeDog(true);
        check(d.dogName().equals(" ")&&d.dog().breed==5,"returning restores incomplete pet");
        d.typeName("  Miso   Moon ");
        check(d.back()&&d.name().equals("Nia 🌊")&&d.style().encode()==style,"back preserves player");
        check(d.next()&&d.dogName().equals("  Miso   Moon ")&&d.next(),"forward preserves dog");
        String saved="1,123,5,4,3,2,100,80,Miso Moon";
        check(d.dog().save(123).equals(saved),"exact summarized dog");
        d.dress(1,0);d.customize(0,1,2,3);d.typeName("Leak");d.includeDog(false);
        check(d.name().equals("Nia 🌊")&&d.style().encode()==style&&d.dog().save(123).equals(saved),
            "detached editors cannot change the summary");
        check(d.next()&&d.page()==Page.REPLACE&&d.ready(),"replacement warning required");
        check(d.back()&&!d.start()&&d.page()==Page.REVIEW,"back cancels replacement");
        check(d.next()&&!d.next()&&d.start()&&d.page()==Page.DONE,"only explicit start after warning");
        check(d.dog().save(123).equals(saved)&&!d.start(),"exactly one custom family");
        int combinations=0;
        for(int breed=0;breed<FamilyDog.BREEDS.length;breed++)
        for(int coat=0;coat<FamilyDog.COATS.length;coat++)
        for(int collar=0;collar<FamilyDog.COLLARS.length;collar++)
        for(int trait=0;trait<FamilyDog.TRAITS.length;trait++){
            FamilyDraft fresh=new FamilyDraft(false);
            fresh.next();fresh.includeDog(true);fresh.customize(breed,coat,collar,trait);
            fresh.typeName("Sunny");
            check(fresh.next()&&fresh.start(),"custom family start");
            FamilyDog dog=fresh.dog();
            check(dog.breed==breed&&dog.coat==coat&&dog.collar==collar&&dog.trait==trait&&
                dog.name.equals("Sunny")&&dog.food==100&&dog.happiness==80,"saved dog matches preview");
            combinations++;
        }
        System.out.println("FamilyDraft PASS "+checks+" checks including "+combinations+" custom dogs");
    }
}
